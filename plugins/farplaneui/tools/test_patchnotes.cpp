// Tests for src/data/patchnotes.hpp (tools/gen_patchnotes.py): the tour's patch notes match CHANGELOG.md's section for
// this version. Fails when the changelog changed and the file wasn't generated again.
#include "data/patchnotes.hpp"
#include "version.hpp"

#include <cstdio>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

namespace
{
    int g_failed = 0;
    void Check(bool ok, const char* what)
    {
        if (!ok)
        {
            std::printf("FAIL: %s\n", what);
            ++g_failed;
        }
    }

    // As gen_patchnotes.py: each "- **lead-in**" of the version's section, without backticks or a closing . or :.
    auto Read(const char* path, const std::string& ver) -> std::vector<std::pair<std::string, std::string>>
    {
        std::vector<std::pair<std::string, std::string>> out;
        std::ifstream f(path);
        std::string line, heading;
        bool inside = false;
        while (std::getline(f, line))
        {
            if (!line.empty() && line.back() == '\r')
                line.pop_back();
            if (line.rfind("## ", 0) == 0)
                inside = line.substr(3) == ver;
            else if (inside && line.rfind("### ", 0) == 0)
                heading = line.substr(4);
            else if (inside && line.rfind("- **", 0) == 0)
            {
                std::string lead = line.substr(4, line.find("**", 4) - 4), clean;
                for (char c : lead)
                    if (c != '`')
                        clean += c;
                while (!clean.empty() && (clean.back() == '.' || clean.back() == ':' || clean.back() == ' '))
                    clean.pop_back();
                out.emplace_back(heading, clean);
            }
        }
        return out;
    }
} // namespace

auto main() -> int
{
    using namespace farplaneui::patchnotes;
    char ver[8] = {};
    farplaneui::FormatPluginVersion(ver, sizeof ver);
    Check(std::string(kVersion) == ver, "the notes are this version's (run tools/gen_patchnotes.py)");
    const auto want = Read(FARPLANEUI_CHANGELOG, ver);
    Check(!want.empty(), "CHANGELOG.md has this version's section");
    bool same = want.size() == std::size(kLines);
    for (size_t i = 0; same && i < want.size(); ++i)
        same = want[i].first == kLines[i].heading && want[i].second == kLines[i].text;
    Check(same, "the notes match CHANGELOG.md (run tools/gen_patchnotes.py)");
    if (g_failed == 0)
        std::printf("patch notes tests passed\n");
    return g_failed == 0 ? 0 : 1;
}
