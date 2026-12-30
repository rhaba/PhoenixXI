--[[
%JOB% profile for LuAshitacast, started by FarplaneUI (Settings > LuAshitacast).

How to fill it: put on the gear you want, then save it under one of these names, either with the page's
"Save what I'm wearing as" buttons or by typing /lac addset <Name>:
    Idle      standing around
    TP        engaged (fighting)
    Resting   while /heal
    Precast   when you start casting (fast cast)
    Midcast   while the spell goes off (potency)
    WS        your weapon skills
    Ability   job abilities
    Ranged    ranged attacks (midshot)
LuAshitacast writes each set into the table below and keeps a copy of this file in its backups folder. A set you
haven't saved yet is skipped, so the profile works from the start. Edit the functions further down as you like:
this file is yours.
]]

local profile = {};
local sets = {
};
profile.Sets = sets;

profile.Packer = {
};

-- Equips a set only when this profile has it.
local function Equip(name)
    local set = sets[name];
    if (type(set) == 'table') then
        gFunc.EquipSet(set);
    end
end

profile.OnLoad = function()
    -- Lets /lac addset (and the page's Save buttons) write your sets into this file.
    gSettings.AllowAddSet = true;
end

profile.OnUnload = function()
end

profile.HandleCommand = function(args)
end

profile.HandleDefault = function()
    local player = gData.GetPlayer();
    if (player.Status == 'Engaged') then
        Equip('TP');
    elseif (player.Status == 'Resting') then
        Equip('Resting');
    else
        Equip('Idle');
    end
end

profile.HandleAbility = function()
    Equip('Ability');
end

profile.HandleItem = function()
end

profile.HandlePrecast = function()
    Equip('Precast');
end

profile.HandleMidcast = function()
    Equip('Midcast');
end

profile.HandlePreshot = function()
end

profile.HandleMidshot = function()
    Equip('Ranged');
end

profile.HandleWeaponskill = function()
    Equip('WS');
end

return profile;
