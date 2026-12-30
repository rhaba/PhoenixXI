// Tests for src/askedname.hpp: a name is only taken from the game when its data is where we expect it.
#include "askedname.hpp"

#include <cstdio>
#include <cstdlib>
#include <limits>
#include <map>
#include <string>

namespace
{
    constexpr uintptr_t kActor = 0x5000, kEntity = 0x9000;
    struct Memory
    {
        std::map<uintptr_t, uintptr_t> at;
        auto U32(uintptr_t a) const -> uintptr_t { const auto i = at.find(a); return i != at.end() ? i->second : 0u; }
    };
    struct Entities
    {
        std::map<int, uintptr_t> entity, actor;
        auto At(uint16_t i) const -> uintptr_t { const auto f = entity.find(i); return f != entity.end() ? f->second : 0u; }
        auto ActorOf(uint16_t i) const -> uintptr_t { const auto f = actor.find(i); return f != actor.end() ? f->second : 0u; }
    };
} // namespace

int main()
{
    int failures = 0;
    const auto check = [&failures](bool ok, const std::string& what) {
        if (!ok)
        {
            std::fprintf(stderr, "FAIL: %s\n", what.c_str());
            ++failures;
        }
    };
    namespace an = farplaneui::askedname;

    const Memory good{{{kActor + 0x70, kEntity}, {kEntity + 0x74, 1024}}};
    const Entities table{{{1024, kEntity}}, {{1024, kActor}}};
    check(an::IndexOf(good, table, kActor) == 1024, "an actor in the game's table");
    check(an::IndexOf(good, table, 0) == 0, "no actor");
    check(an::IndexOf(Memory{}, table, kActor) == 0, "the entity's address can't be read");
    check(an::IndexOf(Memory{{{kActor + 0x70, kEntity}}}, table, kActor) == 0, "the index can't be read");
    check(an::IndexOf(Memory{{{kActor + 0x70, kEntity}, {kEntity + 0x74, 0x900}}}, table, kActor) == 0, "an index past the table");
    check(an::IndexOf(Memory{{{kActor + 0x70, kEntity}, {kEntity + 0x74, 7}}}, table, kActor) == 0, "the data moved: another number where the index was");
    check(an::IndexOf(good, Entities{{{1024, kEntity + 8}}, {{1024, kActor}}}, kActor) == 0, "another entity has that index");
    check(an::IndexOf(good, Entities{{{1024, kEntity}}, {{1024, kActor + 8}}}, kActor) == 0, "another actor belongs to it");

    const float nan = std::numeric_limits<float>::quiet_NaN(), inf = std::numeric_limits<float>::infinity();
    check(an::IsPlace(-127.55f, -6.1f, -76.21f), "a place in Bastok");
    check(!an::IsPlace(nan, 0, 0) && !an::IsPlace(0, inf, 0) && !an::IsPlace(0, 0, 3.0e9f), "not a place");

    check(an::IsText("Claude") && an::IsText("\x90\x92 Claude") && an::IsText("     "), "names, icons and the game's blank names");
    check(!an::IsText("") && !an::IsText("Cl\x01") && !an::IsText("\x7F"), "nothing, and what is no text");

    if (failures == 0)
        std::printf("askedname: ok\n");
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
