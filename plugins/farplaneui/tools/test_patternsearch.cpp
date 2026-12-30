// Headless test for src/patternsearch.hpp (finding places in the game's code, once).
#include "patternsearch.hpp"

#include <cstdio>
#include <random>

using farplaneui::patternsearch::Finder;
using farplaneui::patternsearch::Pattern;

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
    // The plain way, to compare with
    auto Slow(const Pattern& p, const std::vector<uint8_t>& d, size_t from) -> size_t
    {
        for (size_t i = from; i + p.Size() <= d.size(); ++i)
            if (p.At(d.data() + i))
                return i;
        return Pattern::kNone;
    }
    auto Base(const std::vector<uint8_t>& d) -> uintptr_t { return reinterpret_cast<uintptr_t>(d.data()); }
} // namespace

int main()
{
    Check(!Pattern("8B0").Valid() && !Pattern("8BXX").Valid() && !Pattern("").Valid() && !Pattern("????").Valid(), "bad patterns are refused");
    Check(Pattern("8b??0d").Valid() && Pattern("8b??0d").Size() == 3, "lower case and wildcards");

    // The same answers as the plain search, on data where near misses are common
    std::mt19937 rng{5};
    std::vector<uint8_t> data(20000);
    for (auto& b : data)
        b = static_cast<uint8_t>(rng() % 4);
    const char* patterns[] = {"0001", "03??0102", "??0203", "01??", "000000000000", "0302010003020100", "00"};
    bool same = true;
    for (const char* text : patterns)
    {
        const Pattern p(text);
        for (size_t from = 0, n = 0; n < 200; ++n)
        {
            const size_t a = p.Next(data.data(), data.size(), from), b = Slow(p, data, from);
            same = same && a == b;
            if (b == Pattern::kNone)
                break;
            from = b + 1;
        }
    }
    Check(same, "every match in the same place as a plain search");
    Check(Pattern("00010203").Next(data.data(), 3, 0) == Pattern::kNone, "data shorter than the pattern");

    std::vector<uint8_t> d(300, 0x90);
    d[0] = 0xAB, d[1] = 0xCD;                  // at the very start
    d[100] = 0xAB, d[101] = 0xCD;
    d[298] = 0xEF, d[299] = 0x12;              // at the very end
    Finder f;
    Check(f.Find("ABCD") == 0, "no range yet: nothing found");
    f.Range(Base(d), d.size());
    Check(f.Find("ABCD") == Base(d) && f.Find("ABCD", 1) == Base(d) + 100 && f.Find("ABCD", 2) == 0, "first, second and no third match");
    Check(f.FindOnce("ABCD") == 0, "there twice: not a single match");
    Check(f.FindOnce("EF12") == Base(d) + 298, "a match at the very end");
    Check(f.FindOnce("7777") == 0, "not there");

    const int searches = f.Searches();
    for (int i = 0; i < 5; ++i)
        (void)f.Find("ABCD", 2), (void)f.FindOnce("EF12"), (void)f.FindOnce("7777");
    Check(f.Searches() == searches, "asked again: remembered, misses too");

    // Another plugin writes over a place that was found
    d[298] = 0xE9;
    Check(f.FindOnce("EF12") == 0, "changed since: no longer given out");
    d[298] = 0xEF;
    Check(f.FindOnce("EF12") == 0, "a miss is kept until told otherwise");
    f.ForgetMisses();
    Check(f.FindOnce("EF12") == Base(d) + 298, "found again after ForgetMisses");
    Check(f.Find("ABCD") == Base(d), "ForgetMisses keeps what was found");

    // The first copy goes: the second is the only one left
    d[0] = 0x90;
    Check(f.FindOnce("ABCD") == Base(d) + 100, "one of two copies gone: searched again");

    std::vector<uint8_t> other(50, 0);
    f.Range(Base(other), other.size());
    Check(f.Find("ABCD") == 0 && f.Patterns() == 1, "another module: nothing carried over");

    std::printf(failures == 0 ? "All passed\n" : "%d FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
