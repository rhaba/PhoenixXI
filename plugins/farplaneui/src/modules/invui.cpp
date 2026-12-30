/**
 * Farplane UI - shared inventory reading, actions and drag and drop. See invui.hpp.
 */
#include "invui.hpp"
#include "../itemsign.hpp"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstring>
#include <string>
#include <vector>

namespace farplaneui::invui
{
    const char* const kSlotNames[invact::kSlotCount] = {"Main", "Sub", "Range", "Ammo", "Head", "Body", "Hands", "Legs", "Feet", "Neck",
        "Waist", "Ear 1", "Ear 2", "Ring 1", "Ring 2", "Back"};

    namespace
    {
        invact::Pacer pacer;

        auto Now(void) -> double
        {
            using namespace std::chrono;
            return duration<double>(steady_clock::now().time_since_epoch()).count();
        }

        auto ItemName(Context& ctx, uint16_t id) -> std::string
        {
            host::Item* item = ctx.core->GetResourceManager()->GetItemById(id);
            return item != nullptr && item->Name[0] != nullptr ? item->Name[0] : "item " + std::to_string(id);
        }

        void SendNow(Context& ctx, const invact::Packet& p)
        {
            std::vector<uint8_t> buf(p.bytes);
            ctx.core->GetPacketManager()->AddOutgoingPacket(p.id, static_cast<uint32_t>(buf.size()), buf.data());
        }

        auto Refuse(Context& ctx, const std::string& why) -> bool
        {
            ctx.Print("Farplane: " + why);
            return false;
        }
    } // namespace

    auto Inventory(const Context& ctx) -> IInventory*
    {
        auto* mm = ctx.core != nullptr ? ctx.core->GetMemoryManager() : nullptr;
        return mm != nullptr ? mm->GetInventory() : nullptr;
    }

    auto ItemAt(const Context& ctx, uint32_t bag, uint32_t index) -> const Ashita::FFXI::item_t*
    {
        IInventory* inv = Inventory(ctx);
        if (inv == nullptr || bag >= invact::kBagCount || index > invact::kMaxIndex || (bag == 0 && index == 0))
            return nullptr;
        const auto* it = inv->GetContainerItem(bag, index);
        return it != nullptr && it->Id != 0 && it->Id != 0xFFFF ? it : nullptr;
    }

    auto Icon(Context& ctx, host::Item* item) -> IDirect3DTexture8*
    {
        if (item == nullptr || ctx.textures == nullptr || item->ImageSize == 0 || item->ImageSize > sizeof(item->Bitmap))
            return nullptr;
        return ctx.textures->Memory(item->Id, item->Bitmap, item->ImageSize);
    }

    auto FitsSlot(const host::Item* item, uint32_t slot) -> bool
    {
        return item != nullptr && slot < invact::kSlotCount && (item->Slots & (1u << slot)) != 0;
    }

    auto Worn(const Context& ctx, uint32_t slot, uint32_t* bag, uint32_t* index) -> uint16_t
    {
        IInventory* inv = Inventory(ctx);
        const auto* e   = inv != nullptr && slot < invact::kSlotCount ? inv->GetEquippedItem(slot) : nullptr;
        if (e == nullptr)
            return 0;
        // equipmententry_t::Index packs the container in bits 8-15 and the index in 0-7 (as mod_equip.cpp reads it).
        const uint32_t b = (e->Index & 0xFF00u) >> 8, i = e->Index & 0xFFu;
        const auto* it   = i != 0 ? ItemAt(ctx, b, i) : nullptr;
        if (it == nullptr)
            return 0;
        if (bag != nullptr)
            *bag = b;
        if (index != nullptr)
            *index = i;
        return it->Id;
    }

    auto FindOwned(const Context& ctx, uint16_t itemId, uint32_t* bag, uint32_t* index) -> bool
    {
        for (const auto& b : invact::kBags)
        {
            if (!b.equippable)
                continue;
            for (uint32_t i = 1; i <= invact::kMaxIndex; ++i)
            {
                const auto* it = ItemAt(ctx, b.id, i);
                if (it != nullptr && it->Id == itemId && !invact::Locked(it->Flags))
                {
                    *bag   = b.id;
                    *index = i;
                    return true;
                }
            }
        }
        return false;
    }

    auto EquipItem(Context& ctx, uint32_t bag, uint32_t index, uint32_t slot) -> bool
    {
        const auto* it = ItemAt(ctx, bag, index);
        if (it == nullptr)
            return Refuse(ctx, "that item is no longer there.");
        host::Item* item = ctx.core->GetResourceManager()->GetItemById(it->Id);
        if (!FitsSlot(item, slot))
            return Refuse(ctx, ItemName(ctx, it->Id) + " doesn't go in " + kSlotNames[slot] + ".");
        const auto p = invact::Equip(bag, index, slot);
        if (!p)
            return Refuse(ctx, std::string(invact::Bag(bag) != nullptr ? invact::Bag(bag)->name : "that bag") +
                                   " can't equip directly. Move the item to your inventory or a wardrobe first.");
        SendNow(ctx, *p);
        return true;
    }

    auto UnequipSlot(Context& ctx, uint32_t slot) -> bool
    {
        if (Worn(ctx, slot) == 0)
            return false; // nothing on: not an error, just nothing to do
        const auto p = invact::Unequip(slot);
        if (!p)
            return Refuse(ctx, "no such equipment slot.");
        SendNow(ctx, *p);
        return true;
    }

    auto MoveItem(Context& ctx, uint32_t fromBag, uint32_t index, uint32_t toBag) -> bool
    {
        const auto* it = ItemAt(ctx, fromBag, index);
        if (it == nullptr)
            return Refuse(ctx, "that item is no longer there.");
        if (invact::Locked(it->Flags))
            return Refuse(ctx, ItemName(ctx, it->Id) + " is equipped or in your bazaar. Take it off first.");
        IInventory* inv = Inventory(ctx);
        if (inv != nullptr && inv->GetContainerCount(toBag) >= inv->GetContainerCountMax(toBag))
            return Refuse(ctx, std::string(invact::Bag(toBag) != nullptr ? invact::Bag(toBag)->name : "That bag") + " is full.");
        auto p = invact::Move(fromBag, index, toBag, it->Count);
        if (!p)
            return Refuse(ctx, "Mog House bags (Safe, Storage, Locker) open only at your Mog House. Use the game's menu there.");
        if (!pacer.Push(std::move(*p)))
            return Refuse(ctx, "too many item moves are waiting. Try again in a moment.");
        return true;
    }

    auto DropItem(Context& ctx, uint32_t index, uint32_t count) -> bool
    {
        const auto* it = ItemAt(ctx, 0, index);
        if (it == nullptr)
            return Refuse(ctx, "that item is no longer in your inventory.");
        if (invact::Locked(it->Flags))
            return Refuse(ctx, ItemName(ctx, it->Id) + " is equipped or in your bazaar. Take it off first.");
        auto p = invact::Drop(0, index, std::min(count, it->Count));
        if (!p || !pacer.Push(std::move(*p)))
            return Refuse(ctx, "couldn't queue the drop.");
        return true;
    }

    auto SortBag(Context& ctx, uint32_t bag) -> bool
    {
        auto p = invact::Sort(bag);
        if (!p)
            return Refuse(ctx, "that bag sorts only at your Mog House.");
        if (!pacer.Push(std::move(*p)))
            return Refuse(ctx, "too many item actions are waiting. Try again in a moment.");
        return true;
    }

    auto UseItem(Context& ctx, const host::Item* item) -> bool
    {
        if (item == nullptr || item->Name[0] == nullptr)
            return false;
        const std::string name(item->Name[0]);
        if (name.find('"') != std::string::npos) // resource text; never let it close the quoted argument
            return Refuse(ctx, "can't use an item whose name has a quote in it.");
        ctx.core->GetChatManager()->QueueCommand(-1, ("/item \"" + name + "\" <me>").c_str());
        return true;
    }

    void Pump(Context& ctx)
    {
        if (ctx.core == nullptr)
            return;
        if (mod::Zoning(ctx))
        {
            pacer.Clear(); // bag indexes are not stable across a zone; let the player redo it
            return;
        }
        if (auto p = pacer.Next(Now()))
            SendNow(ctx, *p);
    }

    void SlotDragDrop(Context& ctx, host::Gui* gui, uint32_t slot, host::Item* worn)
    {
        if (worn != nullptr && gui->BeginDragDropSource(ImGuiDragDropFlags_None))
        {
            const DragSlot d{static_cast<uint8_t>(slot)};
            gui->SetDragDropPayload(kSlotPayload, &d, sizeof(d));
            gui->Text("Take off %s", worn->Name[0] != nullptr ? worn->Name[0] : "item");
            gui->EndDragDropSource();
        }
        if (gui->BeginDragDropTarget())
        {
            if (const ImGuiPayload* pl = gui->AcceptDragDropPayload(kItemPayload); pl != nullptr && pl->DataSize == static_cast<int>(sizeof(DragItem)))
            {
                DragItem d{};
                std::memcpy(&d, pl->Data, sizeof(d));
                EquipItem(ctx, d.bag, d.index, slot);
            }
            gui->EndDragDropTarget();
        }
    }

    void Tooltip(host::Gui* gui, const std::string& name, const std::string& text, const host::Item* item, const Ashita::FFXI::item_t* it)
    {
        const std::string signer = item != nullptr && it != nullptr ? itemsign::Signer(it->Extra, item->Type, item->Flags) : std::string{};
        if (!gui->BeginTooltip())
            return;
        gui->Text("%s", name.c_str());
        if (!text.empty())
            gui->Text("%s", text.c_str());
        // Who signed it: bottom right, at twice the size.
        if (!signer.empty())
        {
            const float textW = std::max(gui->CalcTextSize(name.c_str()).x, gui->CalcTextSize(text.c_str()).x);
            const std::string by = "[" + signer + "]";
            gui->PushFont(nullptr, gui->GetFontSize() * 2.0f);
            gui->SetCursorPosX(gui->GetCursorPosX() + std::max(0.0f, textW - gui->CalcTextSize(by.c_str()).x));
            gui->Text("%s", by.c_str());
            gui->PopFont();
        }
        gui->EndTooltip();
    }

    auto SlotPicker(Context& ctx, host::Gui* gui, uint32_t slot) -> bool
    {
        auto* res   = ctx.core->GetResourceManager();
        bool picked = false;
        int shown   = 0;
        gui->TextDisabled("%s", kSlotNames[slot]);
        if (Worn(ctx, slot) != 0 && gui->Selectable("(take off)"))
            picked = UnequipSlot(ctx, slot);
        for (const auto& b : invact::kBags)
        {
            if (!b.equippable)
                continue;
            for (uint32_t i = 1; i <= invact::kMaxIndex; ++i)
            {
                const auto* it = ItemAt(ctx, b.id, i);
                host::Item* item    = it != nullptr ? res->GetItemById(it->Id) : nullptr;
                if (item == nullptr || !FitsSlot(item, slot))
                    continue;
                ++shown;
                gui->PushID(static_cast<int>(b.id * 100 + i));
                const bool on = it->Flags == invact::kStatusEquipped;
                char label[96]{};
                ::sprintf_s(label, "%s%s  (%s)", on ? "* " : "", item->Name[0] != nullptr ? item->Name[0] : "?", b.name);
                if (gui->Selectable(label, on))
                    picked = EquipItem(ctx, b.id, i, slot);
                if (gui->IsItemHovered())
                    Tooltip(gui, item->Name[0] != nullptr ? item->Name[0] : "?", item->Description[0] != nullptr ? item->Description[0] : "", item, it);
                gui->PopID();
            }
        }
        if (shown == 0)
            gui->TextDisabled("Nothing you carry fits here.");
        return picked;
    }

    auto SetName(const host::Item* item) -> std::string
    {
        if (item == nullptr)
            return {};
        const char* en  = item->Name[2];
        const char* def = item->Name[0];
        const char* n   = (en != nullptr && en[0] != '\0') ? en : def;
        return n != nullptr ? std::string(n) : std::string();
    }

    auto AcceptSetDrop(Context& ctx, host::Gui* gui, uint32_t slot, host::Item** out) -> bool
    {
        if (!gui->BeginDragDropTarget())
            return false;
        auto* res   = ctx.core->GetResourceManager();
        host::Item* item = nullptr;
        if (const ImGuiPayload* pl = gui->AcceptDragDropPayload(kItemPayload); pl != nullptr && pl->DataSize == static_cast<int>(sizeof(DragItem)))
        {
            DragItem d{};
            std::memcpy(&d, pl->Data, sizeof(d));
            item = res->GetItemById(d.id);
        }
        else if (const ImGuiPayload* ps = gui->AcceptDragDropPayload(kSlotPayload); ps != nullptr && ps->DataSize == static_cast<int>(sizeof(DragSlot)))
        {
            DragSlot d{};
            std::memcpy(&d, ps->Data, sizeof(d));
            const uint16_t id = d.slot < invact::kSlotCount ? Worn(ctx, d.slot) : 0;
            item              = id != 0 ? res->GetItemById(id) : nullptr;
        }
        gui->EndDragDropTarget();
        if (item == nullptr)
            return false;
        if (!FitsSlot(item, slot))
            return Refuse(ctx, SetName(item) + " doesn't go in " + kSlotNames[slot] + ", so the set wasn't changed.");
        *out = item;
        return true;
    }

} // namespace farplaneui::invui
