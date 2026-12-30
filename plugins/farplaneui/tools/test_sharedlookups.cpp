// Panels ask the shared files for what they need from the game; none of them looks for itself. This reads the source
// and fails when one does, so the copies that used to be in every panel can't come back.
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace
{
    struct Rule
    {
        const char* text;
        const char* instead;
        std::vector<std::string> allowed; // files, or folders ending in '/'
    };
    const std::vector<Rule> kRules = {
        {"FindPattern(", "gamecode::Find or gamecode::FindOnce", {}},
        {"\"FFXiMain.dll\"", "gamecode::Game", {"gamecode.cpp", "host/"}}, // host/: comparison builds only
        {"IMAGE_NT_HEADERS*>", "gamecode::Game", {"gamecode.cpp", "host/"}},
        {"+ 0x46 +", "gamecode::ForEachWindow", {"gamewindows.hpp", "modules/common.cpp"}}, // common.cpp: the top menu's name
        {".RawData()", "packets::Packet::As", {"modules/mod_craft.cpp", "modules/mod_targetcast.cpp"}}, // its own tested reader; a trace
        {"(data, size, 0x", "packets.hpp", {}},
        {"data[0x", "packets.hpp", {"tellpacket.hpp", "action.hpp"}},
    };
    auto Allowed(const Rule& r, const std::string& file) -> bool
    {
        for (const auto& a : r.allowed)
            if (a.back() == '/' ? file.rfind(a, 0) == 0 : file == a)
                return true;
        return false;
    }
} // namespace

int main()
{
    namespace fs = std::filesystem;
    int files = 0, failures = 0;
    for (const auto& entry : fs::recursive_directory_iterator(SOURCE_DIR))
    {
        const auto ext = entry.path().extension();
        if (ext != ".cpp" && ext != ".hpp" && ext != ".h" && ext != ".inc")
            continue;
        ++files;
        const std::string file = fs::relative(entry.path(), SOURCE_DIR).generic_string();
        std::ifstream in(entry.path(), std::ios::binary);
        std::string line;
        for (int n = 1; std::getline(in, line); ++n)
        {
            const std::string code = line.substr(0, line.find("//"));
            for (const Rule& r : kRules)
                if (code.find(r.text) != std::string::npos && !Allowed(r, file))
                {
                    ++failures;
                    std::printf("FAIL: src/%s:%d has %s; use %s\n", file.c_str(), n, r.text, r.instead);
                }
        }
    }
    if (files < 100)
    {
        ++failures;
        std::printf("FAIL: only %d source files found in %s\n", files, SOURCE_DIR);
    }
    std::printf(failures == 0 ? "All passed\n" : "%d FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
