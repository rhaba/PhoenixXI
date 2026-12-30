/**
 * Farplane UI - takes over the names the game draws (see gamenames.hpp).
 *
 * The client draws each entity's name from the actor's name method (FFXiMain.dll), which ends in
 *   push eax; lea edx,[esp+1Ch]; push ecx; push edx; mov ecx,esi; call <name draw>
 * with the actor in ecx. <name draw> is a thiscall taking five stack arguments: it returns at once when the word at
 * actor+0xB2 is set, otherwise it pushes the five again, calls the routine that draws the text and pops them with
 * `add esp,14h; ret 14h`. The call's return value is not used (the next instruction, mov eax,[esi], overwrites it).
 *
 * Facts, and where they come from:
 *   - That this call draws entity names and takes the actor in ecx, the same pointer host::Entity::GetActorPointer gives:
 *     HeadsUp (Subligar/headsup, GPL-3.0), src/native_locate.cpp:316 (kEntityNameCallLead) and
 *     src/native_hook.cpp:196 (its gate on this call notes ecx as the actor and matches it to GetActorPointer).
 *     Only these facts are used; the code here is our own.
 *   - The bytes around the call and of the routine it calls, the ret 14h, and the unused return value: checked in our
 *     own disassembly of a FFXiMain.dll memory dump (call at RVA 0xD068C, routine at RVA 0xD0880). Both patterns
 *     below match exactly once in that dump.
 *   - The five arguments, from our own disassembly of the caller and of the text routine behind <name draw> (RVA 0x86210):
 *     the position (three floats), the text (at most 36 bytes are drawn; icons are bytes of 0x80 and up), the scale, the
 *     name's colour and the icons' colour ([actor+7Ch]). The actor's entity is at +0x70, its index at entity+0x74: both
 *     checked against the game's table of entities for every name (askedname.hpp).
 *     <name draw> skips actors whose word at +0xB2 is set, so the gate leaves those to it.
 *
 * The write: the call's 4-byte relative target (call + 1) is pointed at NameGate. Nothing else in the client changes.
 * Install refuses unless both patterns match exactly once and the call goes to code in a loaded module: the routine the
 * second pattern found, or another hook on the same call (Tsunagi's name settings). NameGate then stands in front of that
 * hook and passes on to it every name it doesn't hide (namehook.hpp). Remove writes back the target it found, only if the
 * call still points at NameGate.
 */
#include "gamenames.hpp"
#include "gamecode.hpp"

#include "../askedname.hpp"
#include "../namehook.hpp"
#include "common.hpp"

#include <cstring>

namespace farplaneui::gamenames
{
    namespace
    {
        // The name method's last loads and pushes, the call (wild target), and the instructions after it.
        constexpr const char* kCallPattern = "8B4E7C8B5424188B44241483C40C51528D4C2428508D54241C51528BCEE8????????8B068BCEFF90D0000000";
        constexpr uintptr_t kCallAt        = 0x1D; // the E8 inside kCallPattern
        // The name draw routine: cmp word [ecx+0B2h],0; jne; the five loads and pushes; call; add esp,14h; ret 14h.
        constexpr const char* kDrawPattern = "6683B9B200000000????8B4424148B4C24108B54240C508B44240C518B4C240C525051E8????????83C414C21400";
        constexpr uint8_t kCallOpcode      = 0xE8;
        constexpr uintptr_t kCallLength    = 5;

        using NameDraw_f = void(__thiscall*)(uintptr_t actor, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t);

        // Written and read on the game's render thread only (Present and the game's own draw), never at once.
        uintptr_t g_nameDraw = 0; // the game's routine, or the hook that was there; kept after Remove, as a pinned gate is still reached
        uintptr_t g_callSite = 0; // the E8 we retargeted, 0 while not installed
        int32_t g_originalRel = 0;
        uintptr_t g_leftWith  = 0; // g_nameDraw, when a hook over the gate kept it in use past Remove (namehook::Decide)
        Asked g_asked[kMaxNames]{};
        size_t g_askedCount = 0;
        bool g_hide          = false;
        // A name asked for more often than this without a Take: the nameplates have stopped (a module fault turns them off
        // without a Release), so the game's names come back instead of staying hidden. Frames, not time: a slow frame
        // would show both.
        constexpr uint8_t kMaxUntaken = 3;
        constexpr uintptr_t kActorUnnamed = 0xB2; // kDrawPattern reads it, so a client it matches has it there
        host::Entity* g_entities = nullptr;
        uint32_t g_refused       = 0;

        // The game's table of entities, for askedname::IndexOf.
        struct Entities
        {
            auto At(uint16_t i) const -> uintptr_t { return reinterpret_cast<uintptr_t>(g_entities->GetRawEntity(i)); }
            auto ActorOf(uint16_t i) const -> uintptr_t { return g_entities->GetActorPointer(i); }
        };

        // The position and the text the call was given. False if they can't be read. Free of C++ objects, for __try.
        auto Copy(uintptr_t position, uintptr_t text, float (&at)[3], char (&out)[askedname::kTextBytes + 1]) -> bool
        {
            __try
            {
                std::memcpy(at, reinterpret_cast<const void*>(position), sizeof at);
                const auto* s = reinterpret_cast<const char*>(text);
                size_t n      = 0;
                for (; n < askedname::kTextBytes && s[n] != '\0'; ++n)
                    out[n] = s[n];
                out[n] = '\0';
                return true;
            }
            __except (EXCEPTION_EXECUTE_HANDLER)
            {
                return false;
            }
        }

        // Whether the nameplates have it. False when there's no room, or nobody takes them.
        auto Note(uintptr_t actor, uintptr_t position, uintptr_t text, uint32_t color, uint32_t iconColor) -> bool
        {
            for (size_t i = 0; i < g_askedCount; ++i)
                if (g_asked[i].actor == actor)
                {
                    if (g_asked[i].times < kMaxUntaken)
                        ++g_asked[i].times;
                    return g_asked[i].times < kMaxUntaken;
                }
            if (g_askedCount >= kMaxNames)
                return false;
            Asked& a = g_asked[g_askedCount];
            a.index  = askedname::IndexOf(gamecode::MemoryReader{}, Entities{}, actor);
            float at[3]{};
            if (a.index == 0 || !Copy(position, text, at, a.text) || !askedname::IsPlace(at[0], at[1], at[2]) || !askedname::IsText(a.text))
            {
                ++g_refused;
                return false;
            }
            a.actor   = actor;
            a.hasHead = headanchor::Read(gamecode::MemoryReader{}, actor, a.head);
            a.x = at[0], a.y = at[1], a.z = at[2];
            a.color     = color;
            a.iconColor = iconColor;
            a.times     = 0;
            ++g_askedCount;
            return true;
        }

        // Stands in for the game's thiscall: the actor in ecx and five stack arguments the callee pops (ret 14h).
        // __fastcall takes ecx and edx (a scratch pointer the caller leaves there, unused) and pops the rest the same way.
        void __fastcall NameGate(uintptr_t actor, uintptr_t, uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e)
        {
            // A name that isn't what we take it for stays the game's (askedname.hpp).
            if (*reinterpret_cast<const uint16_t*>(actor + kActorUnnamed) == 0 && Note(actor, a, b, d, e) && g_hide)
                return;
            reinterpret_cast<NameDraw_f>(g_nameDraw)(actor, a, b, c, d, e);
        }

        auto ReadRel(uintptr_t call) -> int32_t { return host::SafeRead<int32_t>(call + 1, 0); }
        auto RelTo(uintptr_t call, uintptr_t target) -> int32_t { return static_cast<int32_t>(target - (call + kCallLength)); }
        // Code in a loaded module: what a name call can be passed on to.
        auto IsModuleCode(uintptr_t at) -> bool
        {
            constexpr DWORD kExecutable = PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;
            MEMORY_BASIC_INFORMATION m{};
            return ::VirtualQuery(reinterpret_cast<const void*>(at), &m, sizeof(m)) != 0 && m.State == MEM_COMMIT && m.Type == MEM_IMAGE &&
                   (m.Protect & kExecutable) != 0 && (m.Protect & PAGE_GUARD) == 0;
        }
        auto WriteRel(uintptr_t call, int32_t rel) -> bool
        {
            void* at  = reinterpret_cast<void*>(call + 1);
            DWORD old = 0;
            if (!::VirtualProtect(at, sizeof(rel), PAGE_EXECUTE_READWRITE, &old))
                return false;
            std::memcpy(at, &rel, sizeof(rel));
            ::FlushInstructionCache(::GetCurrentProcess(), at, sizeof(rel));
            ::VirtualProtect(at, sizeof(rel), old, &old);
            return true;
        }
    } // namespace

    auto Install(host::Entity* entities, std::string& why) -> bool
    {
        if (g_callSite != 0)
            return true;
        if (entities == nullptr)
        {
            why = "the client's entities are not there yet";
            return false;
        }
        g_entities = entities;
        gamecode::ForgetMisses(); // the player may have unloaded what changed them
        if (!gamecode::Game())
        {
            why = "FFXiMain.dll is not loaded";
            return false;
        }
        const uintptr_t lead = gamecode::FindOnce(kCallPattern);
        if (lead == 0)
        {
            why = "the client's entity name call was not found exactly once (another client version?)";
            return false;
        }
        if (gamecode::FindOnce(kDrawPattern) == 0)
        {
            why = "the client's name draw routine was not found exactly once (another client version, or another plugin changed it)";
            return false;
        }
        const uintptr_t call = lead + kCallAt;
        const int32_t original = ReadRel(call);
        const uintptr_t target = host::SafeRead<uint8_t>(call, 0) == kCallOpcode ? call + kCallLength + static_cast<uintptr_t>(original) : 0;
        const auto plan = namehook::Decide(target, IsModuleCode(target), reinterpret_cast<uintptr_t>(&NameGate), g_leftWith);
        if (plan.act == namehook::Do::Refuse)
        {
            why = "the entity name call does not go to code in a loaded module";
            return false;
        }
        g_nameDraw   = plan.forward;
        g_askedCount = 0;
        g_hide       = false;
        if (plan.act == namehook::Do::Write && !WriteRel(call, RelTo(call, reinterpret_cast<uintptr_t>(&NameGate))))
        {
            why = "the client's code could not be made writable";
            return false;
        }
        // Resumed: the call holds the other hook's target, so what to put back is still the one saved when the gate went in.
        if (plan.act == namehook::Do::Write)
            g_originalRel = original;
        g_leftWith = 0;
        g_callSite = call;
        return true;
    }

    void Remove(void)
    {
        g_askedCount = 0;
        g_hide       = false;
        if (g_callSite == 0)
            return;
        if (ReadRel(g_callSite) == RelTo(g_callSite, reinterpret_cast<uintptr_t>(&NameGate)))
            WriteRel(g_callSite, g_originalRel);
        else
        {
            // Another hook went in over ours and may still call the gate: keep this DLL loaded for the process.
            HMODULE self = nullptr;
            ::GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN, reinterpret_cast<LPCWSTR>(&NameGate), &self);
            g_leftWith = g_nameDraw;
        }
        g_callSite = 0;
    }

    auto Installed(void) -> bool
    {
        return g_callSite != 0;
    }

    auto Refused(void) -> uint32_t
    {
        return g_refused;
    }

    void Take(std::vector<Asked>& out)
    {
        out.assign(g_asked, g_asked + g_askedCount);
        g_askedCount = 0;
    }

    void Hide(bool hide)
    {
        g_hide = hide;
    }
} // namespace farplaneui::gamenames
