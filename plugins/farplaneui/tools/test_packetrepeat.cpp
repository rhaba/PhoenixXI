// Headless test for src/packetrepeat.hpp (packets the server sent twice).
#include "packetrepeat.hpp"

#include <cstdio>
#include <vector>

using farplaneui::packetrepeat::Filter;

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
    auto Packet(uint16_t id, uint16_t sequence, uint8_t body) -> std::vector<uint8_t>
    {
        std::vector<uint8_t> p(28, body);
        p[0] = static_cast<uint8_t>(id);
        p[1] = static_cast<uint8_t>((id >> 8) | ((p.size() / 4) << 1));
        p[2] = static_cast<uint8_t>(sequence);
        p[3] = static_cast<uint8_t>(sequence >> 8);
        return p;
    }
    auto Repeated(Filter& f, uint16_t id, uint16_t sequence, uint8_t body) -> bool
    {
        const auto p = Packet(id, sequence, body);
        return f.Repeated(id, static_cast<uint32_t>(p.size()), p.data());
    }
}

int main(void)
{
    Filter f;
    Check(!Repeated(f, 0x028, 100, 25), "the first attack counts");
    Check(!Repeated(f, 0x029, 100, 25), "a message in the same buffer counts");
    Check(Repeated(f, 0x028, 100, 25), "the same attack sent again does not count");
    Check(Repeated(f, 0x029, 100, 25), "the same message sent again does not count");
    Check(Repeated(f, 0x028, 100, 25), "nor a third time");
    Check(!Repeated(f, 0x028, 101, 25), "the same damage in a later buffer is a new attack");
    Check(!Repeated(f, 0x028, 101, 26), "another attack in that buffer counts");
    Check(!Repeated(f, 0x02D, 7, 1) && Repeated(f, 0x02D, 7, 1), "experience sent again does not count");
    Check(!Repeated(f, 0x037, 7, 1) && !Repeated(f, 0x037, 7, 1), "a state packet always passes");

    Check(!Repeated(f, 0x00A, 1, 0), "a zone-in passes");
    Check(!Repeated(f, 0x028, 100, 25), "the sequence starts over in a new zone");

    Filter many;
    for (uint16_t s = 0; s < 1000; ++s)
        Check(!Repeated(many, 0x028, s, 9), "a long fight's attacks all count");
    Check(Repeated(many, 0x028, 999, 9), "the last one sent again, after many, does not");

    Check(!f.Repeated(0x028, 0, nullptr) && !f.Repeated(0x028, 0, nullptr), "no data is never a repeat");

    std::printf("packetrepeat: %d failures\n", failures);
    return failures == 0 ? 0 : 1;
}
