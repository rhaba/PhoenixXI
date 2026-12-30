// Headless test for src/namehook.hpp: a game call that Tsunagi and FarplaneUI both hook, in every order.
#include "namehook.hpp"

#include <cstdio>

using namespace farplaneui::namehook;

namespace
{
    int failures = 0;
    void Check(bool ok, const char* what)
    {
        if (!ok)
        {
            ++failures;
            std::printf("FAIL: %s\n", what);
        }
    }

    // The call and the three routines a name can go through, by address.
    constexpr uintptr_t kGame = 0x1000, kTsunagi = 0x2000, kGate = 0x3000;
    struct Client
    {
        uintptr_t call{kGame};
        uintptr_t tsunagiNext{0}, gateNext{0};
        uintptr_t original{0}, leftWith{0};
        bool installed{false}, hiding{false};

        void TsunagiHooks()
        {
            tsunagiNext = call;
            call        = kTsunagi;
        }
        auto Install() -> bool
        {
            const Plan p = Decide(call, true, kGate, leftWith);
            if (p.act == Do::Refuse)
                return false;
            gateNext = p.forward;
            if (p.act == Do::Write)
            {
                original = call;
                call     = kGate;
            }
            return installed = true;
        }
        void Remove()
        {
            leftWith = 0;
            if (call == kGate)
                call = original;
            else
                leftWith = gateNext;
            installed = hiding = false;
        }
        // How a name ends: 'g' drawn by the game, 'h' hidden, 'x' the hooks call each other for ever. viaTsunagi: Tsunagi saw it.
        auto Draw(bool& viaTsunagi) const -> char
        {
            viaTsunagi   = false;
            uintptr_t at = call;
            for (int step = 0; step < 10; ++step)
            {
                if (at == kGame)
                    return 'g';
                if (at == kTsunagi)
                {
                    viaTsunagi = true;
                    at         = tsunagiNext;
                }
                else if (hiding)
                    return 'h';
                else
                    at = gateNext;
            }
            return 'x';
        }
    };
    void Expect(const Client& c, char end, bool tsunagi, const char* what)
    {
        bool via = false;
        Check(c.Draw(via) == end && via == tsunagi, what);
    }
}

int main(void)
{
    {
        Client c; // Ashita: no one else
        Check(c.Install(), "alone: goes in");
        Expect(c, 'g', false, "alone: a name passes to the game");
        c.hiding = true;
        Expect(c, 'h', false, "alone: a hidden name stops");
        c.Remove();
        Check(c.call == kGame, "alone: the call is put back");
    }
    {
        Client c; // Tsunagi first, as it always is when a player loads FarplaneUI
        c.TsunagiHooks();
        for (int round = 0; round < 3; ++round)
        {
            Check(c.Install(), "over Tsunagi: goes in");
            Expect(c, 'g', true, "over Tsunagi: a name still goes through Tsunagi");
            c.hiding = true;
            Expect(c, 'h', false, "over Tsunagi: a hidden name stops");
            c.Remove();
            Check(c.call == kTsunagi, "over Tsunagi: Tsunagi's hook is put back");
            Expect(c, 'g', true, "over Tsunagi: names draw after we leave");
        }
    }
    {
        Client c; // Tsunagi hooks while we are in, then we leave and come back
        Check(c.Install(), "under Tsunagi: goes in");
        c.TsunagiHooks();
        c.hiding = true;
        Expect(c, 'h', true, "under Tsunagi: a hidden name stops");
        c.Remove();
        Check(c.call == kTsunagi, "under Tsunagi: its hook is left alone");
        Expect(c, 'g', true, "under Tsunagi: names draw after we leave");
        Check(c.Install(), "under Tsunagi: comes back");
        Expect(c, 'g', true, "under Tsunagi: coming back does not make a loop");
        c.hiding = true;
        Expect(c, 'h', true, "under Tsunagi: hides again");
    }
    Check(Decide(0x5000, false, kGate, 0).act == Do::Refuse, "a call into memory that is not code is left alone");
    Check(Decide(0, true, kGate, 0).act == Do::Refuse, "an unreadable call is left alone");
    Check(Decide(kGate, true, kGate, 0).act == Do::Refuse, "never passes names to itself");

    std::printf("namehook: %d failures\n", failures);
    return failures == 0 ? 0 : 1;
}
