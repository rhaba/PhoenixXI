// FarplaneUI's own LuAshitacast scripts (assets/luashitacast/*.lua) compile as Lua 5.1, the dialect LuAshitacast
// runs. A syntax error there only shows in game, when LuAshitacast refuses the file: probe.lua shipped in 3.36 with
// a "]]" inside its --[[ ]] header comment, which ended the comment early.
#include <cstdio>
#include <filesystem>
#include <string>

extern "C++" {
#include "lua.h"
#include "lauxlib.h"
#include "lualib.h"
}

int main()
{
    int failed = 0, files = 0, rag = 0;
    const std::filesystem::path dir = FARPLANEUI_LAC_DIR;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(dir)) // rag\ too: the vendored profiles
    {
        if (entry.path().extension() != ".lua")
            continue;
        ++files;
        rag += entry.path().string().find("\\rag\\") != std::string::npos || entry.path().string().find("/rag/") != std::string::npos;
        lua_State* L = luaL_newstate();
        const std::string file = entry.path().string();
        if (luaL_loadfile(L, file.c_str()) != 0)
        {
            ++failed;
            std::printf("FAIL: %s\n", lua_tostring(L, -1));
        }
        lua_close(L);
    }
    if (files < 2)
    {
        std::printf("FAIL: expected probe.lua and starter.lua in %s, found %d .lua files\n", dir.string().c_str(), files);
        ++failed;
    }
    if (rag != 26) // 18 job profiles and 8 common files (assets/luashitacast/rag/README.md)
    {
        std::printf("FAIL: expected Rag's 26 .lua files under rag\\, found %d\n", rag);
        ++failed;
    }
    std::printf("lacscripts: %d files (%d of them Rag's), %d failed\n", files, rag, failed);
    return failed == 0 ? 0 : 1;
}
