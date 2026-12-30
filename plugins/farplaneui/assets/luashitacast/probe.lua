--[==[
FarplaneUI: reports LuAshitacast's state to the FarplaneUI plugin (Settings > LuAshitacast).

FarplaneUI's own file, not part of LuAshitacast. FarplaneUI sends `/lac exec dofile([[<this file>]])`, so it runs
inside LuAshitacast's Lua state and can read its globals (gProfile, gSettings, gState). It only reads them. The
report is "key=value" lines raised as the plugin event 'farplaneui_lac_state' (parsed by src/luashitacast.cpp).
]==]

local ok, err = pcall(function ()
    local lines = { 'farplaneui-lac 1' };
    local function add(key, value)
        -- One line per field: a newline inside a value would start a bogus field.
        lines[#lines + 1] = key .. '=' .. tostring(value):gsub('[%c]', ' ');
    end
    local function flag(v) return v and '1' or '0'; end

    add('version', (type(addon) == 'table' and addon.version) or '');

    local profile = (type(gProfile) == 'table') and gProfile or nil;
    add('loaded', flag(profile ~= nil));
    -- LuAshitacast sets FilePath / FileName only for a profile that has OnLoad.
    add('path', (profile and type(profile.FilePath) == 'string') and profile.FilePath or '');
    add('name', (profile and type(profile.FileName) == 'string') and profile.FileName or '');
    local sets = 0;
    if (profile and type(profile.Sets) == 'table') then
        for _ in pairs(profile.Sets) do sets = sets + 1; end
    end
    add('sets', sets);

    local settings = (type(gSettings) == 'table') and gSettings or {};
    add('debug', flag(settings.Debug == true));
    add('safecall', flag(settings.SafeCall ~= false));
    add('addset', flag(settings.AllowAddSet == true));

    local locks = {};
    local disabled = (type(gState) == 'table' and type(gState.Disabled) == 'table') and gState.Disabled or {};
    for i = 1, 16 do locks[i] = flag(disabled[i] == true); end
    add('locked', table.concat(locks));

    add('addon', (type(addon) == 'table' and addon.name) or '');

    local text = table.concat(lines, '\n');
    local plugins = AshitaCore:GetPluginManager();
    if ((ashita.addons_version or 0) >= 4.2) then
        -- Pointer + size form; the buffer lives until this function returns, after RaiseEvent has delivered it.
        local ffi = require('ffi');
        local buffer = ffi.new('char[?]', #text + 1, text);
        plugins:RaiseEvent('farplaneui_lac_state', tonumber(ffi.cast('uint32_t', buffer)), #text);
    else
        plugins:RaiseEvent('farplaneui_lac_state', text:totable());
    end
end);

if (not ok) then
    print('[FarplaneUI] LuAshitacast report failed: ' .. tostring(err));
end
