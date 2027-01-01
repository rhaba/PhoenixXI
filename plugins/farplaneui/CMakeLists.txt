####################################################################################################
# Farplane UI - Ashita v4 Plugin
####################################################################################################

cmake_minimum_required(VERSION 3.22)

set(ASHITA_PROJECT_NAME "FarplaneUI")
project(${ASHITA_PROJECT_NAME} CXX)

set(CMAKE_MODULE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/cmake)

if (NOT CMAKE_BUILD_PARALLEL_LEVEL)
    include(ProcessorCount)
    ProcessorCount(N)
    if (NOT N EQUAL 0)
        set(CMAKE_BUILD_PARALLEL_LEVEL ${N})
    endif()
endif()

find_package(AshitaSDK REQUIRED)
ashita_sdk_initialize()

enable_testing()
add_executable(test_craft EXCLUDE_FROM_ALL
    "tools/test_craft.cpp"
    "src/ember_craft.cpp"
    "src/ember_craft_engine.cpp"
    "src/ember_craft_data.cpp")
target_include_directories(test_craft PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_definitions(test_craft PRIVATE NOMINMAX EMBER_CRAFT_ALLOW_SEND=1)
target_compile_features(test_craft PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_craft PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME craft COMMAND test_craft)

add_executable(test_chatinput EXCLUDE_FROM_ALL "tools/test_chatinput.cpp")
target_include_directories(test_chatinput PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_chatinput PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_chatinput PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME chatinput COMMAND test_chatinput)

add_executable(test_chatexpand EXCLUDE_FROM_ALL "tools/test_chatexpand.cpp")
target_include_directories(test_chatexpand PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_chatexpand PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_chatexpand PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME chatexpand COMMAND test_chatexpand)

add_executable(test_jobline EXCLUDE_FROM_ALL "tools/test_jobline.cpp")
target_include_directories(test_jobline PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_jobline PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_jobline PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME jobline COMMAND test_jobline)

add_executable(test_luashitacast EXCLUDE_FROM_ALL "tools/test_luashitacast.cpp" "src/luashitacast.cpp")
target_include_directories(test_luashitacast PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_luashitacast PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_luashitacast PRIVATE /EHsc /W4 /WX /utf-8)
endif()
add_test(NAME luashitacast COMMAND test_luashitacast)

add_executable(test_lacfiles EXCLUDE_FROM_ALL "tools/test_lacfiles.cpp" "src/lacfiles.cpp")
target_include_directories(test_lacfiles PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_definitions(test_lacfiles PRIVATE FARPLANEUI_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_features(test_lacfiles PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_lacfiles PRIVATE /EHsc /W4 /WX /utf-8)
endif()
add_test(NAME lacfiles COMMAND test_lacfiles)

add_executable(test_gameinput EXCLUDE_FROM_ALL "tools/test_gameinput.cpp")
target_include_directories(test_gameinput PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_gameinput PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_gameinput PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME gameinput COMMAND test_gameinput)

add_executable(test_tracelog EXCLUDE_FROM_ALL "tools/test_tracelog.cpp")
target_include_directories(test_tracelog PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_tracelog PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_tracelog PRIVATE /EHsc /W4 /WX /utf-8)
endif()
add_test(NAME tracelog COMMAND test_tracelog)

add_executable(test_fishcast EXCLUDE_FROM_ALL "tools/test_fishcast.cpp")
target_include_directories(test_fishcast PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_fishcast PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_fishcast PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME fishcast COMMAND test_fishcast)

add_executable(test_closekey EXCLUDE_FROM_ALL "tools/test_closekey.cpp")
target_include_directories(test_closekey PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_closekey PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_closekey PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME closekey COMMAND test_closekey)

add_executable(test_copyimage EXCLUDE_FROM_ALL "tools/test_copyimage.cpp")
target_include_directories(test_copyimage PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_copyimage PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_copyimage PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME copyimage COMMAND test_copyimage)

add_executable(test_corroll EXCLUDE_FROM_ALL "tools/test_corroll.cpp")
target_include_directories(test_corroll PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_corroll PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_corroll PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME corroll COMMAND test_corroll)

add_executable(test_hptext EXCLUDE_FROM_ALL "tools/test_hptext.cpp")
target_include_directories(test_hptext PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_hptext PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_hptext PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME hptext COMMAND test_hptext)

add_executable(test_docktheme EXCLUDE_FROM_ALL "tools/test_docktheme.cpp")
target_include_directories(test_docktheme PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_docktheme PRIVATE cxx_std_20)
if (MSVC)
    target_compile_options(test_docktheme PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME docktheme COMMAND test_docktheme)

add_executable(test_panelswitch EXCLUDE_FROM_ALL "tools/test_panelswitch.cpp")
target_include_directories(test_panelswitch PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_panelswitch PRIVATE cxx_std_20)
target_compile_definitions(test_panelswitch PRIVATE SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/src")
if (MSVC)
    target_compile_options(test_panelswitch PRIVATE /W4 /WX /utf-8 /EHsc)
endif()
add_test(NAME panelswitch COMMAND test_panelswitch)

add_executable(test_fishresult EXCLUDE_FROM_ALL "tools/test_fishresult.cpp")
target_include_directories(test_fishresult PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_fishresult PRIVATE cxx_std_20)
if (MSVC)
    target_compile_options(test_fishresult PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME fishresult COMMAND test_fishresult)

add_executable(test_skillchains EXCLUDE_FROM_ALL "tools/test_skillchains.cpp")
target_include_directories(test_skillchains PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_skillchains PRIVATE cxx_std_20)
if (MSVC)
    target_compile_options(test_skillchains PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME skillchains COMMAND test_skillchains)

add_executable(test_whatsnew EXCLUDE_FROM_ALL "tools/test_whatsnew.cpp")
target_include_directories(test_whatsnew PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_whatsnew PRIVATE cxx_std_20)
if (MSVC)
    target_compile_options(test_whatsnew PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME whatsnew COMMAND test_whatsnew)

add_executable(test_patchnotes EXCLUDE_FROM_ALL "tools/test_patchnotes.cpp")
target_include_directories(test_patchnotes PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_patchnotes PRIVATE cxx_std_20)
target_compile_definitions(test_patchnotes PRIVATE FARPLANEUI_CHANGELOG="${CMAKE_CURRENT_SOURCE_DIR}/CHANGELOG.md")
if (MSVC)
    target_compile_options(test_patchnotes PRIVATE /W4 /WX /utf-8 /EHsc)
endif()
add_test(NAME patchnotes COMMAND test_patchnotes)

add_executable(test_tourlist EXCLUDE_FROM_ALL "tools/test_tourlist.cpp")
target_include_directories(test_tourlist PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_tourlist PRIVATE cxx_std_20)
if (MSVC)
    target_compile_options(test_tourlist PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME tourlist COMMAND test_tourlist)

add_executable(test_docklayout EXCLUDE_FROM_ALL "tools/test_docklayout.cpp")
target_include_directories(test_docklayout PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_docklayout PRIVATE cxx_std_20)
if (MSVC)
    target_compile_options(test_docklayout PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME docklayout COMMAND test_docklayout)

add_executable(test_arrangement EXCLUDE_FROM_ALL "tools/test_arrangement.cpp")
target_include_directories(test_arrangement PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_arrangement PRIVATE cxx_std_20)
if (MSVC)
    target_compile_options(test_arrangement PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME arrangement COMMAND test_arrangement)

add_executable(test_dockgeometry EXCLUDE_FROM_ALL "tools/test_dockgeometry.cpp")
target_include_directories(test_dockgeometry PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_dockgeometry PRIVATE cxx_std_20)
if (MSVC)
    target_compile_options(test_dockgeometry PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME dockgeometry COMMAND test_dockgeometry)

# The dock's panels at each one's own scale (dockarrange.hpp).
add_executable(test_dockarrange EXCLUDE_FROM_ALL "tools/test_dockarrange.cpp")
target_include_directories(test_dockarrange PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_dockarrange PRIVATE cxx_std_20)
if (MSVC)
    target_compile_options(test_dockarrange PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME dockarrange COMMAND test_dockarrange)

# The chat log stays at its newest line through a change of size (chatfollow.hpp).
add_executable(test_chatfollow EXCLUDE_FROM_ALL "tools/test_chatfollow.cpp")
target_include_directories(test_chatfollow PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_chatfollow PRIVATE cxx_std_20)
if (MSVC)
    target_compile_options(test_chatfollow PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME chatfollow COMMAND test_chatfollow)

add_executable(test_dockplaces EXCLUDE_FROM_ALL "tools/test_dockplaces.cpp")
target_include_directories(test_dockplaces PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_dockplaces PRIVATE cxx_std_20)
if (MSVC)
    target_compile_options(test_dockplaces PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME dockplaces COMMAND test_dockplaces)

add_executable(test_tellpacket EXCLUDE_FROM_ALL "tools/test_tellpacket.cpp")
target_include_directories(test_tellpacket PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_tellpacket PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_tellpacket PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME tellpacket COMMAND test_tellpacket)

add_executable(test_version EXCLUDE_FROM_ALL "tools/test_version.cpp")
target_include_directories(test_version PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_definitions(test_version PRIVATE "FARPLANE_SOURCE_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}\"")
target_compile_features(test_version PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_version PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME version COMMAND test_version)

add_executable(test_inventory_actions EXCLUDE_FROM_ALL "tools/test_inventory_actions.cpp")
target_include_directories(test_inventory_actions PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_inventory_actions PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_inventory_actions PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME inventory_actions COMMAND test_inventory_actions)

add_executable(test_invorder EXCLUDE_FROM_ALL "tools/test_invorder.cpp")
target_include_directories(test_invorder PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_invorder PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_invorder PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME invorder COMMAND test_invorder)

add_executable(test_crystal EXCLUDE_FROM_ALL "tools/test_crystal.cpp")
target_include_directories(test_crystal PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_crystal PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_crystal PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME crystal COMMAND test_crystal)

add_executable(test_itemsign EXCLUDE_FROM_ALL "tools/test_itemsign.cpp")
target_include_directories(test_itemsign PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_itemsign PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_itemsign PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME itemsign COMMAND test_itemsign)

add_executable(test_killcount EXCLUDE_FROM_ALL "tools/test_killcount.cpp")
target_include_directories(test_killcount PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_killcount PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_killcount PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME killcount COMMAND test_killcount)

add_executable(test_namehook EXCLUDE_FROM_ALL "tools/test_namehook.cpp")
target_include_directories(test_namehook PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_namehook PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_namehook PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME namehook COMMAND test_namehook)

add_executable(test_packetrepeat EXCLUDE_FROM_ALL "tools/test_packetrepeat.cpp")
target_include_directories(test_packetrepeat PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_packetrepeat PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_packetrepeat PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME packetrepeat COMMAND test_packetrepeat)

add_executable(test_damagecount EXCLUDE_FROM_ALL "tools/test_damagecount.cpp")
target_include_directories(test_damagecount PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_damagecount PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_damagecount PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME damagecount COMMAND test_damagecount)

add_executable(test_questtext EXCLUDE_FROM_ALL "tools/test_questtext.cpp")
target_include_directories(test_questtext PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_questtext PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_questtext PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME questtext COMMAND test_questtext)

add_executable(test_iniwrite EXCLUDE_FROM_ALL "tools/test_iniwrite.cpp")
target_include_directories(test_iniwrite PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_iniwrite PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_iniwrite PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME iniwrite COMMAND test_iniwrite)

add_executable(test_iniwriter EXCLUDE_FROM_ALL "tools/test_iniwriter.cpp" "src/iniwriter.cpp")
target_include_directories(test_iniwriter PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_iniwriter PRIVATE cxx_std_17)
target_compile_definitions(test_iniwriter PRIVATE NOMINMAX)
if (MSVC)
    target_compile_options(test_iniwriter PRIVATE /W4 /WX /utf-8 /EHsc)
endif()
add_test(NAME iniwriter COMMAND test_iniwriter)

# The real Ashita.h, no Ashita: checks that a settings save never calls Ashita.
add_executable(test_cfgrecorder EXCLUDE_FROM_ALL "tools/test_cfgrecorder.cpp")
target_include_directories(test_cfgrecorder PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
ashita_sdk_attach(test_cfgrecorder)
target_compile_definitions(test_cfgrecorder PRIVATE NOMINMAX)
if (MSVC)
    target_compile_options(test_cfgrecorder PRIVATE /W4 /utf-8 /EHa)
endif()
add_test(NAME cfgrecorder COMMAND test_cfgrecorder)

add_executable(test_railsides EXCLUDE_FROM_ALL "tools/test_railsides.cpp")
target_include_directories(test_railsides PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_railsides PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_railsides PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME railsides COMMAND test_railsides)

add_executable(test_mapwheel EXCLUDE_FROM_ALL "tools/test_mapwheel.cpp")
target_include_directories(test_mapwheel PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_mapwheel PRIVATE cxx_std_17)
if(MSVC)
    target_compile_options(test_mapwheel PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME mapwheel COMMAND test_mapwheel)

add_executable(test_timergroup EXCLUDE_FROM_ALL "tools/test_timergroup.cpp")
target_include_directories(test_timergroup PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_timergroup PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_timergroup PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME timergroup COMMAND test_timergroup)

add_executable(test_mapgrid EXCLUDE_FROM_ALL "tools/test_mapgrid.cpp")
target_include_directories(test_mapgrid PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_mapgrid PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_mapgrid PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME mapgrid COMMAND test_mapgrid)
add_executable(test_chatpalette EXCLUDE_FROM_ALL "tools/test_chatpalette.cpp")
target_include_directories(test_chatpalette PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_chatpalette PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_chatpalette PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME chatpalette COMMAND test_chatpalette)
add_executable(test_roundmap EXCLUDE_FROM_ALL "tools/test_roundmap.cpp")
target_include_directories(test_roundmap PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_roundmap PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_roundmap PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME roundmap COMMAND test_roundmap)

add_executable(test_tileband EXCLUDE_FROM_ALL "tools/test_tileband.cpp")
target_include_directories(test_tileband PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_tileband PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_tileband PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME tileband COMMAND test_tileband)

add_executable(test_readable EXCLUDE_FROM_ALL "tools/test_readable.cpp")
target_include_directories(test_readable PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_readable PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_readable PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME readable COMMAND test_readable)

# The logout watch (loginwatch.hpp): off the screen at the title screen, and each character noticed.
add_executable(test_loginwatch EXCLUDE_FROM_ALL "tools/test_loginwatch.cpp")
target_include_directories(test_loginwatch PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_loginwatch PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_loginwatch PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME loginwatch COMMAND test_loginwatch)

# Keys and clicks only for what is drawn (usability/overlaykeys.hpp).
add_executable(test_overlaykeys EXCLUDE_FROM_ALL "tools/test_overlaykeys.cpp")
target_include_directories(test_overlaykeys PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_overlaykeys PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_overlaykeys PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME overlaykeys COMMAND test_overlaykeys)

add_executable(test_pointsmath EXCLUDE_FROM_ALL "tools/test_pointsmath.cpp")
target_include_directories(test_pointsmath PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_pointsmath PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_pointsmath PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME pointsmath COMMAND test_pointsmath)

add_executable(test_phtimers EXCLUDE_FROM_ALL "tools/test_phtimers.cpp")
target_include_directories(test_phtimers PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_phtimers PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_phtimers PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME phtimers COMMAND test_phtimers)

add_executable(test_worldinfo EXCLUDE_FROM_ALL "tools/test_worldinfo.cpp" "src/data/worldinfo_data.cpp")
target_include_directories(test_worldinfo PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_worldinfo PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_worldinfo PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME worldinfo COMMAND test_worldinfo)

add_executable(test_npcdb EXCLUDE_FROM_ALL "tools/test_npcdb.cpp" "src/npcdb.cpp")
target_include_directories(test_npcdb PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_definitions(test_npcdb PRIVATE "FARPLANE_SOURCE_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}\"")
target_compile_features(test_npcdb PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_npcdb PRIVATE /EHsc /W4 /WX /utf-8)
endif()
add_test(NAME npcdb COMMAND test_npcdb)

add_executable(test_skillup EXCLUDE_FROM_ALL "tools/test_skillup.cpp" "src/skillup.cpp")
target_include_directories(test_skillup PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_definitions(test_skillup PRIVATE "FARPLANE_SOURCE_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}\"")
target_compile_features(test_skillup PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_skillup PRIVATE /EHsc /W4 /WX /utf-8)
endif()
add_test(NAME skillup COMMAND test_skillup)

add_executable(test_updatecheck EXCLUDE_FROM_ALL "tools/test_updatecheck.cpp")
target_include_directories(test_updatecheck PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_updatecheck PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_updatecheck PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME updatecheck COMMAND test_updatecheck)

add_executable(test_fishbar EXCLUDE_FROM_ALL "tools/test_fishbar.cpp")
target_include_directories(test_fishbar PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_fishbar PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_fishbar PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME fishbar COMMAND test_fishbar)

add_executable(test_panelkeys EXCLUDE_FROM_ALL "tools/test_panelkeys.cpp")
target_include_directories(test_panelkeys PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_panelkeys PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_panelkeys PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME panelkeys COMMAND test_panelkeys)

add_executable(test_platebillboard EXCLUDE_FROM_ALL "tools/test_platebillboard.cpp")
target_include_directories(test_platebillboard PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_platebillboard PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_platebillboard PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME platebillboard COMMAND test_platebillboard)

add_executable(test_hiddenmenus EXCLUDE_FROM_ALL "tools/test_hiddenmenus.cpp")
target_include_directories(test_hiddenmenus PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_hiddenmenus PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_hiddenmenus PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME hiddenmenus COMMAND test_hiddenmenus)

add_executable(test_railedges EXCLUDE_FROM_ALL "tools/test_railedges.cpp")
target_include_directories(test_railedges PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_railedges PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_railedges PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME railedges COMMAND test_railedges)

add_executable(test_targetbox EXCLUDE_FROM_ALL "tools/test_targetbox.cpp")
target_include_directories(test_targetbox PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_targetbox PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_targetbox PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME targetbox COMMAND test_targetbox)
add_executable(test_nativeui EXCLUDE_FROM_ALL "tools/test_nativeui.cpp")
target_include_directories(test_nativeui PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_nativeui PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_nativeui PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME nativeui COMMAND test_nativeui)
add_executable(test_askedname EXCLUDE_FROM_ALL "tools/test_askedname.cpp")
target_include_directories(test_askedname PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_askedname PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_askedname PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME askedname COMMAND test_askedname)
add_executable(test_headanchor EXCLUDE_FROM_ALL "tools/test_headanchor.cpp")
target_include_directories(test_headanchor PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_headanchor PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_headanchor PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME headanchor COMMAND test_headanchor)
add_executable(test_pearlart EXCLUDE_FROM_ALL "tools/test_pearlart.cpp")
target_include_directories(test_pearlart PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_pearlart PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_pearlart PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME pearlart COMMAND test_pearlart)
add_executable(test_partydeath EXCLUDE_FROM_ALL "tools/test_partydeath.cpp")
target_include_directories(test_partydeath PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_partydeath PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_partydeath PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME partydeath COMMAND test_partydeath)
add_executable(test_nameicons EXCLUDE_FROM_ALL "tools/test_nameicons.cpp")
target_include_directories(test_nameicons PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_nameicons PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_nameicons PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME nameicons COMMAND test_nameicons)

# The game's own name icons out of its files (src/gameicons.hpp).
add_executable(test_gameicons EXCLUDE_FROM_ALL "tools/test_gameicons.cpp")
target_include_directories(test_gameicons PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_gameicons PRIVATE cxx_std_20)
if (MSVC)
    target_compile_options(test_gameicons PRIVATE /W4 /WX /utf-8 /EHsc)
endif()
add_test(NAME gameicons COMMAND test_gameicons)
add_executable(test_lettering EXCLUDE_FROM_ALL "tools/test_lettering.cpp")
target_include_directories(test_lettering PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_lettering PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_lettering PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME lettering COMMAND test_lettering)
add_executable(test_menustrip EXCLUDE_FROM_ALL "tools/test_menustrip.cpp")
target_include_directories(test_menustrip PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_menustrip PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_menustrip PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME menustrip COMMAND test_menustrip)
add_executable(test_netreadout EXCLUDE_FROM_ALL "tools/test_netreadout.cpp")
target_include_directories(test_netreadout PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_netreadout PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_netreadout PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME netreadout COMMAND test_netreadout)
add_executable(test_patternsearch EXCLUDE_FROM_ALL "tools/test_patternsearch.cpp")
target_include_directories(test_patternsearch PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_patternsearch PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_patternsearch PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME patternsearch COMMAND test_patternsearch)

add_executable(test_packets EXCLUDE_FROM_ALL "tools/test_packets.cpp")
target_include_directories(test_packets PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_packets PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_packets PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME packets COMMAND test_packets)
add_executable(test_gamewindows EXCLUDE_FROM_ALL "tools/test_gamewindows.cpp")
target_include_directories(test_gamewindows PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_gamewindows PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_gamewindows PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME gamewindows COMMAND test_gamewindows)
# Reads the source: panels must ask gamecode.hpp, not search or read for themselves.
add_executable(test_sharedlookups EXCLUDE_FROM_ALL "tools/test_sharedlookups.cpp")
target_include_directories(test_sharedlookups PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_sharedlookups PRIVATE cxx_std_17)
target_compile_definitions(test_sharedlookups PRIVATE SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/src")
if (MSVC)
    target_compile_options(test_sharedlookups PRIVATE /W4 /WX /utf-8 /EHsc)
endif()
add_test(NAME sharedlookups COMMAND test_sharedlookups)
# The pyreflies' batch against ID3DXSprite, pixel by pixel on a real device (reports skipped without one).
add_executable(test_quadbatch EXCLUDE_FROM_ALL "tools/test_quadbatch.cpp")
target_include_directories(test_quadbatch PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src" "${CMAKE_CURRENT_SOURCE_DIR}/Ashita/plugins/sdk")
target_compile_features(test_quadbatch PRIVATE cxx_std_20)
if (MSVC)
    target_compile_options(test_quadbatch PRIVATE /W4 /WX /utf-8 /EHa)
    target_link_options(test_quadbatch PRIVATE /SAFESEH:NO /NODEFAULTLIB:libci.lib)
    target_link_libraries(test_quadbatch PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Ashita/plugins/sdk/d3d8/lib/d3d8.lib" "${CMAKE_CURRENT_SOURCE_DIR}/Ashita/plugins/sdk/d3d8/lib/d3dx8.lib" legacy_stdio_definitions)
    target_compile_definitions(test_quadbatch PRIVATE NOMINMAX)
endif()
add_test(NAME quadbatch COMMAND test_quadbatch)
set_tests_properties(quadbatch PROPERTIES SKIP_RETURN_CODE 77)
add_executable(test_targetpick EXCLUDE_FROM_ALL "tools/test_targetpick.cpp")
target_include_directories(test_targetpick PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_targetpick PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_targetpick PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME targetpick COMMAND test_targetpick)

add_executable(test_ember_glow EXCLUDE_FROM_ALL "tools/test_ember_glow.cpp")
target_include_directories(test_ember_glow PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_ember_glow PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_ember_glow PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME ember_glow COMMAND test_ember_glow)

add_executable(test_readylayout EXCLUDE_FROM_ALL "tools/test_readylayout.cpp")
target_include_directories(test_readylayout PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_readylayout PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_readylayout PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME readylayout COMMAND test_readylayout)

add_executable(test_magichit EXCLUDE_FROM_ALL "tools/test_magichit.cpp" "src/mobresist.cpp" "src/mobdb.cpp")
target_include_directories(test_magichit PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_definitions(test_magichit PRIVATE "FARPLANE_SOURCE_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}\"")
target_compile_features(test_magichit PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_magichit PRIVATE /EHsc /W4 /WX /utf-8)
endif()
add_test(NAME magichit COMMAND test_magichit)

add_executable(test_aggrocolor EXCLUDE_FROM_ALL "tools/test_aggrocolor.cpp")
target_include_directories(test_aggrocolor PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_aggrocolor PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_aggrocolor PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME aggrocolor COMMAND test_aggrocolor)

add_executable(test_moblevels EXCLUDE_FROM_ALL "tools/test_moblevels.cpp")
target_include_directories(test_moblevels PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_moblevels PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_moblevels PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME moblevels COMMAND test_moblevels)

add_executable(test_panellayout EXCLUDE_FROM_ALL "tools/test_panellayout.cpp")
target_include_directories(test_panellayout PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_panellayout PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_panellayout PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME panellayout COMMAND test_panellayout)

add_executable(test_renderhook EXCLUDE_FROM_ALL "tools/test_renderhook.cpp")
target_include_directories(test_renderhook PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_renderhook PRIVATE cxx_std_17)
target_compile_definitions(test_renderhook PRIVATE NOMINMAX)
if (MSVC)
    target_compile_options(test_renderhook PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME renderhook COMMAND test_renderhook)

add_executable(test_notifyresync EXCLUDE_FROM_ALL "tools/test_notifyresync.cpp")
target_include_directories(test_notifyresync PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_notifyresync PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_notifyresync PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME notifyresync COMMAND test_notifyresync)

add_executable(test_seams EXCLUDE_FROM_ALL "tools/test_seams.cpp")
target_include_directories(test_seams PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_seams PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_seams PRIVATE /W4 /WX /utf-8)
endif()
add_test(NAME seams COMMAND test_seams)

####################################################################################################
# Lua 5.1.5: the LuAshitacast page checks a profile compiles before writing it (src/luasource.cpp)
####################################################################################################

# Lua 5.1.5 (third_party, MIT). Compiled as C++ so a Lua error is a C++ exception that unwinds our
# destructors instead of a longjmp over them. /EHa and /MD(d) match the plugin (FindAshitaSDK.cmake).
file(GLOB FARPLANE_LUA_SRC "${CMAKE_CURRENT_SOURCE_DIR}/third_party/lua-5.1.5/src/*.c")
set_source_files_properties(${FARPLANE_LUA_SRC} PROPERTIES LANGUAGE CXX)
add_library(farplane_lua STATIC ${FARPLANE_LUA_SRC})
target_include_directories(farplane_lua PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/third_party/lua-5.1.5/src")
if (MSVC)
    target_compile_options(farplane_lua PRIVATE /TP /EHa /W0)
endif()

# FarplaneUI's LuAshitacast scripts compile (Lua 5.1, as LuAshitacast runs them).
add_executable(test_lacscripts EXCLUDE_FROM_ALL "tools/test_lacscripts.cpp")
target_link_libraries(test_lacscripts PRIVATE farplane_lua)
target_compile_features(test_lacscripts PRIVATE cxx_std_17)
target_compile_definitions(test_lacscripts PRIVATE FARPLANEUI_LAC_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets/luashitacast")
if (MSVC)
    target_compile_options(test_lacscripts PRIVATE /EHa /W4 /WX /utf-8)
endif()
add_test(NAME lacscripts COMMAND test_lacscripts)

# LuAshitacast profiles' sets in their files (src/lacsets.cpp, on luasource's lexing and slot edits).
add_executable(test_lacsets EXCLUDE_FROM_ALL "tools/test_lacsets.cpp" "src/lacsets.cpp" "src/luasource.cpp")
target_link_libraries(test_lacsets PRIVATE farplane_lua)
target_include_directories(test_lacsets PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_definitions(test_lacsets PRIVATE FARPLANEUI_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_features(test_lacsets PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_lacsets PRIVATE /EHa /W4 /WX /utf-8)
endif()
add_test(NAME lacsets COMMAND test_lacsets)

# The set editor window's logic (src/lacedit.cpp): priority lists, undo, set groups, broken-profile checks, picker.
add_executable(test_lacedit EXCLUDE_FROM_ALL "tools/test_lacedit.cpp" "src/lacedit.cpp" "src/lacsets.cpp" "src/luasource.cpp")
target_link_libraries(test_lacedit PRIVATE farplane_lua)
target_include_directories(test_lacedit PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(test_lacedit PRIVATE cxx_std_17)
if (MSVC)
    target_compile_options(test_lacedit PRIVATE /EHa /W4 /WX /utf-8)
endif()
add_test(NAME lacedit COMMAND test_lacedit)

set(${ASHITA_PROJECT_NAME}_res
    )

set(${ASHITA_PROJECT_NAME}_src
    "src/exports.def"
    "src/farplaneui.cpp"
    "src/farplaneui.hpp"
    "src/host/host.hpp"
    "src/host/host.cpp"
    "src/host/config_diff.hpp"
    "src/host/config_diff.cpp"
    "src/host/gui_switch.hpp"
    "src/host/gui_switch.cpp"
    "src/host/gui_tsunagi.hpp"
    "src/host/state_probe.cpp"
    "src/host/state_diff.cpp"
    "src/host/resource_diff.cpp"
    "src/host/packet_diff.cpp"
    "src/host/chat_diff.cpp"
    "src/action.hpp"
    "src/guard.cpp"
    "src/guard.hpp"
    "src/gamecode.cpp"
    "src/mask.cpp"
    "src/mask.hpp"
    "src/settings.cpp"
    "src/settings.hpp"
    "src/iniwriter.cpp"
    "src/iniwriter.hpp"
    "src/iniwrite.hpp"
    "src/cfgrecorder.hpp"
    "src/theme.hpp"
    "src/cfgui.cpp"
    "src/cfgui.hpp"
    "src/data/party_recasts.hpp"
    "src/lsgate.hpp"
    "src/mobdb.cpp"
    "src/mobdb.hpp"
    "src/npcdb.cpp"
    "src/npcdb.hpp"
    "src/skillup.cpp"
    "src/skillup.hpp"
    "src/modules/targetbar_npc.cpp"
    "src/modules/targetbar_npc.hpp"
    "src/worldring.cpp"
    "src/worldring.hpp"
    "src/module.hpp"
    "src/ui.cpp"
    "src/modules.hpp"
    "src/chatparse.cpp"
    "src/chatparse.hpp"
    "src/arrangement.hpp"
    "src/dockgeometry.hpp"
    "src/docklayout.hpp"
    "src/docktheme.hpp"
    "src/theme_colours.hpp"
    "src/ember.cpp"
    "src/httpget.cpp"
    "src/ember_rail.cpp"
    "src/usability/dock_places.hpp"
    "src/usability/ember_access.cpp"
    "src/usability/ember_alerts.cpp"
    "src/usability/ember_edit.cpp"
    "src/usability/ember_help.cpp"
    "src/usability/ember_profiles.cpp"
    "src/usability/ember_session.cpp"
    "src/usability/ember_usab_common.cpp"
    "src/usability/ember_usability.cpp"
    "src/usability/ember_usability_ashita.cpp"
    "src/usability/usab_host.cpp"
    "src/ember_craft.cpp"
    "src/ember_craft_engine.cpp"
    "src/ember_craft_data.cpp"
    "src/ember_craft_ashita.cpp"
    "src/ember_craft_ui.cpp"
    "src/modules/mod_craft.cpp"
    "src/ember_style.h"
    "src/ember_fonts.cpp"
    "src/party_row.cpp"
    "src/data/quest_db.hpp"
    "src/modules/mod_quests.cpp"
    "src/modules/mod_tracker.cpp"
    "src/modules/mod_framefont.cpp"
    "src/modules/mod_luashitacast.cpp"
    "src/modules/lacsetswin.cpp"
    "src/luashitacast.cpp"
    "src/luashitacast.hpp"
    "src/lacfiles.cpp"
    "src/lacfiles.hpp"
    "src/lacedit.cpp"
    "src/lacedit.hpp"
    "src/lacsets.cpp"
    "src/lacsets.hpp"
    "src/luasource.cpp"
    "src/luasource.hpp"
    "src/data/tracker_ids.hpp"
    "src/modules/mod_treasure.cpp"
    "src/modules/mod_loot.cpp"
    "src/modules/mod_shadows.cpp"
    "src/modules/mod_pad.cpp"
    "src/modules/mod_mobfx.cpp"
    "src/modules/mod_pbuffs.cpp"
    "src/modules/mod_skillchain.cpp"
    "src/modules/mod_cor.cpp"
    "src/modules/mod_combattext.cpp"
    "src/modules/mod_nameplates.cpp"
    "src/modules/gamenames.cpp"
    "src/modules/gamenames.hpp"
    "src/platetext.cpp"
    "src/platetext.hpp"
    "src/modules/mod_crankwatch.cpp"
    "src/data/cor_rolls.hpp"
    "src/data/skillchains.hpp"
    "src/data/party_buffs.hpp"
    "src/autotrans.cpp"
    "src/autotrans.hpp"
    "src/data/mob_debuffs.hpp"
    "src/ember.hpp"
    "src/modules/bars.cpp"
    "src/modules/common.cpp"
    "src/modules/common.hpp"
    "src/modules/mod_mask.cpp"
    "src/modules/mod_party.cpp"
    "src/modules/mod_chat.cpp"
    "src/modules/chatpublish.cpp"
    "src/modules/chatclient.cpp"
    "src/modules/chatclient.hpp"
    "src/modules/mod_minimap.cpp"
    "src/modules/mod_inventory.cpp"
    "src/modules/mod_equip.cpp"
    "src/modules/mod_items.cpp"
    "src/modules/invui.cpp"
    "src/modules/invui.hpp"
    "src/inventory_actions.hpp"
    "src/timergroup.hpp"
    "src/railsides.hpp"
    "src/mapwheel.hpp"
    "src/phtimers.hpp"
    "src/pointsmath.hpp"
    "src/mapgrid.hpp"
    "src/chatpalette.hpp"
    "src/roundmap.hpp"
    "src/tileband.hpp"
    "src/aggrocolor.hpp"
    "src/moblevels.hpp"
    "src/modules/mod_native.cpp"
    "src/modules/mod_panels.cpp"
    "src/modules/mod_target.cpp"
    "src/modules/mod_targetbar.cpp"
    "src/modules/targetbar_magic.cpp"
    "src/modules/targetbar_magic.hpp"
    "src/magichit.hpp"
    "src/mobresist.cpp"
    "src/mobresist.hpp"
    "src/modules/mod_targetcast.cpp"
    "src/modules/mod_points.cpp"
    "src/modules/mod_skillup.cpp"
    "src/zonemap.hpp"
    "src/modules/mod_ticks.cpp"
    "src/modules/mod_notify.cpp"
    "src/modules/mod_recast.cpp"
    "src/modules/mod_castbar.cpp"
    "src/modules/mod_status.cpp"
    "src/modules/mod_enemy.cpp"
    "src/modules/mod_readycheck.cpp"
    "src/modules/mod_alliance.cpp"
    "src/modules/mod_compass.cpp"
    "src/modules/mod_worldinfo.cpp"
    "src/modules/ember_world.cpp"
    "src/modules/mod_fishbar.cpp"
    "src/modules/mod_menuhelp.cpp"
    "src/modules/mod_network.cpp"
    "src/modules/mod_panelkeys.cpp"
    "src/emberglow.cpp"
    "src/modeldraw.cpp"
    "src/modules/mod_update.cpp"
    "src/worldinfo.hpp"
    "src/data/worldinfo_data.cpp"
    "src/modules/mod_cmdmenu.cpp"
    "src/modules/mod_dps.cpp"
    )

add_library(${ASHITA_PROJECT_NAME} MODULE ${${ASHITA_PROJECT_NAME}_res} ${${ASHITA_PROJECT_NAME}_src})
set_target_properties(${ASHITA_PROJECT_NAME} PROPERTIES
    CXX_EXTENSIONS ON
    CXX_STANDARD_REQUIRED ON
    LINKER_LANGUAGE CXX
    )

if (WIN32)
    set_target_properties(${ASHITA_PROJECT_NAME} PROPERTIES
        OUTPUT_NAME ${ASHITA_PROJECT_NAME}
        LIBRARY_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/bin"
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/bin"
        )
endif()

ashita_sdk_attach(${ASHITA_PROJECT_NAME})
target_include_directories(${ASHITA_PROJECT_NAME} PRIVATE "${CMAKE_SOURCE_DIR}/src" "${CMAKE_SOURCE_DIR}/src/usability")
target_compile_definitions(${ASHITA_PROJECT_NAME} PRIVATE NOMINMAX EMBER_CRAFT_ASHITA EMBER_USABILITY_ASHITA)
target_link_libraries(${ASHITA_PROJECT_NAME} PRIVATE farplane_lua winhttp)

####################################################################################################
# Host comparison (off by default). Builds Tsunagi into the plugin and checks each Ashita answer
# against it at runtime; differences go to <Ashita>\logs\farplaneui_hostdiff.log. Ashita stays in use.
####################################################################################################
option(FARPLANEUI_HOST_DIFF "Compare Ashita with Tsunagi at runtime and log differences" OFF)
set(TSUNAGI_DIR "${CMAKE_SOURCE_DIR}/../tsunagi" CACHE PATH "Tsunagi checkout (only needed for FARPLANEUI_HOST_DIFF)")
if (FARPLANEUI_HOST_DIFF)
    if (NOT EXISTS "${TSUNAGI_DIR}/CMakeLists.txt")
        message(FATAL_ERROR "FARPLANEUI_HOST_DIFF needs a Tsunagi checkout; TSUNAGI_DIR=${TSUNAGI_DIR} has none.")
    endif()
    # Tsunagi's renderer needs d3d8.h; the Ashita SDK in this repo has it.
    set(TSUNAGI_D3D8_INCLUDE_DIR "${CMAKE_SOURCE_DIR}/Ashita/plugins/sdk/d3d8/includes" CACHE PATH "Folder containing d3d8.h" FORCE)
    add_subdirectory("${TSUNAGI_DIR}" "${CMAKE_BINARY_DIR}/tsunagi" EXCLUDE_FROM_ALL)

    # Tsunagi's GUI behind Ashita's GUI interface. A library of its own because it is compiled
    # against Tsunagi's Dear ImGui headers and must not see the Ashita SDK's copy of them
    # (same type names): it gets Tsunagi's include paths and none of the plugin's.
    add_library(farplane_host_tsunagi STATIC
        "src/host/gui_tsunagi.cpp"
        "src/host/gui_tsunagi.hpp"
        "src/host/generated/gui_interface.generated.hpp"
        "src/host/generated/gui_tsunagi.generated.inc"
        )
    target_link_libraries(farplane_host_tsunagi PRIVATE tsunagi_render tsunagi_imgui)
    target_compile_definitions(farplane_host_tsunagi PRIVATE FARPLANEUI_HOST_DIFF=1 NOMINMAX WIN32_LEAN_AND_MEAN)
    set_target_properties(farplane_host_tsunagi PROPERTIES CXX_STANDARD 23 CXX_STANDARD_REQUIRED ON)
    if (MSVC)
        target_compile_options(farplane_host_tsunagi PRIVATE /EHa /W4 /utf-8)
    endif()

    # Device-level test of that library, no game needed: cmake --build <dir> --target test_gui_tsunagi
    add_executable(test_gui_tsunagi EXCLUDE_FROM_ALL "tools/test_gui_tsunagi.cpp")
    target_include_directories(test_gui_tsunagi PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
    target_link_libraries(test_gui_tsunagi PRIVATE farplane_host_tsunagi tsunagi_render tsunagi_imgui)
    target_compile_definitions(test_gui_tsunagi PRIVATE FARPLANEUI_HOST_DIFF=1 NOMINMAX WIN32_LEAN_AND_MEAN)
    set_target_properties(test_gui_tsunagi PROPERTIES CXX_STANDARD 23 CXX_STANDARD_REQUIRED ON
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/tests")
    if (MSVC)
        target_compile_options(test_gui_tsunagi PRIVATE /EHa /W4 /utf-8)
    endif()

    # Tsunagi's signature table, embedded so the comparison build needs no extra file beside it.
    # (One raw string literal: MSVC allows about 16 KB per literal; split it if the table outgrows that.)
    file(READ "${TSUNAGI_DIR}/sigs/ffximain.tsv" FARPLANE_FFXIMAIN_SIGS)
    file(WRITE "${CMAKE_BINARY_DIR}/generated/ffximain_sigs.generated.hpp"
        "// GENERATED from Tsunagi's sigs/ffximain.tsv at configure time. Do not edit.\n#pragma once\ninline constexpr char kFfximainSigs[] = R\"sigs(${FARPLANE_FFXIMAIN_SIGS})sigs\";\n")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${TSUNAGI_DIR}/sigs/ffximain.tsv")
    target_include_directories(${ASHITA_PROJECT_NAME} PRIVATE "${CMAKE_BINARY_DIR}/generated")

    # This project clears CMake's default per-configuration flags (FindAshitaSDK sets the plugin's
    # own), so the Tsunagi libraries would otherwise be compiled with no optimisation at all.
    if (MSVC)
        foreach(lib tsunagi_core tsunagi_game tsunagi_resources tsunagi_packets tsunagi_imgui tsunagi_render farplane_host_tsunagi)
            target_compile_options(${lib} PRIVATE $<$<NOT:$<CONFIG:Debug>>:/O2 /Ob2 /Oi>)
        endforeach()
    endif()

    target_link_libraries(${ASHITA_PROJECT_NAME} PRIVATE tsunagi_core tsunagi_game tsunagi_resources tsunagi_packets farplane_host_tsunagi)
    target_compile_definitions(${ASHITA_PROJECT_NAME} PRIVATE FARPLANEUI_HOST_DIFF=1)
endif()
if (MSVC)
    # Sources are ASCII; /utf-8 keeps MSVC from raising C4819 (an error under /WX) on non-UTF-8 code pages.
    target_compile_options(${ASHITA_PROJECT_NAME} PRIVATE /utf-8)
endif()
ashita_sdk_set_compiler_defaults(${ASHITA_PROJECT_NAME})
ashita_sdk_set_compiler_warn_level(${ASHITA_PROJECT_NAME} 4)
ashita_sdk_set_compiler_warnings_as_errors(${ASHITA_PROJECT_NAME})

# MSVC code analysis (tools/analyze.ps1): null dereferences, overruns, uninitialised reads, format strings.
# On FarplaneUI's own code (the plugin), not the tests or vendored Lua. /analyze:WX- keeps its
# findings warnings under /WX so one build lists them all. Off by default: normal builds are unchanged.
# Left out, on purpose:
#   C6320 / C6322  __except (EXCEPTION_EXECUTE_HANDLER), empty or not: every __except in the plugin (guard, native,
#                  minimap, cmdmenu, chatclient, chatpublish) wraps game memory or a call into the game, where any fault
#                  means "leave it alone". A new __except is reviewed for the same reason.
#   C28159         GetTickCount: every use compares unsigned differences, which stay right across the 49-day wrap.
#   C6262 < 64 KB  stack frames: the plugin runs on the game's main thread (1 MB stack); file reads use 16 KB buffers.
option(FARPLANEUI_ANALYZE "Build the plugin with MSVC /analyze" OFF)
if (MSVC AND FARPLANEUI_ANALYZE)
    set(FARPLANEUI_ANALYZE_FLAGS /analyze /analyze:WX- /analyze:stacksize65536 /wd6320 /wd6322 /wd28159)
    target_compile_options(${ASHITA_PROJECT_NAME} PRIVATE ${FARPLANEUI_ANALYZE_FLAGS})
endif()
ashita_sdk_set_linker_defaults(${ASHITA_PROJECT_NAME})

if (CMAKE_BUILD_TYPE STREQUAL "Debug")
    ashita_sdk_set_linker_enable_debug_linking(${ASHITA_PROJECT_NAME})
else()
    ashita_sdk_set_linker_disable_debug_linking(${ASHITA_PROJECT_NAME})
endif()

# SafeSEH stays OFF: the official example notes it must be disabled when calling Direct3D/D3DX
# functions (the SDK's d3dx8.lib has no SafeSEH tables, so /SAFESEH would fail with LNK2026).
# The mask uses D3DXCreateSprite / D3DXCreateTextureFromFileExA.
target_link_options(${ASHITA_PROJECT_NAME} PRIVATE /SAFESEH:NO)

# Replace the DLL in the game's plugins folder after every build (empty or missing folder = off).
set(FARPLANEUI_DEPLOY_DIR "C:/PhoenixXI/plugins" CACHE PATH "Ashita plugins folder to deploy the built DLL to")
if (FARPLANEUI_DEPLOY_DIR AND EXISTS "${FARPLANEUI_DEPLOY_DIR}")
    add_custom_command(TARGET ${ASHITA_PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -DSRC=$<TARGET_FILE:${ASHITA_PROJECT_NAME}> -DDST_DIR=${FARPLANEUI_DEPLOY_DIR}
                -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/deploy.cmake
        VERBATIM)
endif()

# Python tests for the data tools in tools/. Labelled "script": they have no executable to build. Without Python
# they are left out; without PyYAML they report skipped (exit 77).
find_package(Python3 COMPONENTS Interpreter)
if (Python3_Interpreter_FOUND)
    add_test(NAME phoenix_yaml COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/tools/test_phoenix_yaml.py")
    set_tests_properties(phoenix_yaml PROPERTIES LABELS script SKIP_RETURN_CODE 77)
    add_test(NAME gen_skillup COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/tools/test_gen_skillup.py")
    set_tests_properties(gen_skillup PROPERTIES LABELS script SKIP_RETURN_CODE 77)
endif()

# `tests` builds every headless test: each add_test above (named <name>, run by test_<name>, except "script"
# tests). The list comes from the add_test calls, so a new test joins it without another edit
# and ctest never runs a stale test_<name>.exe left in the build folder.
get_property(FARPLANEUI_TESTS DIRECTORY PROPERTY TESTS)
set(FARPLANEUI_TEST_TARGETS)
foreach (name IN LISTS FARPLANEUI_TESTS)
    get_test_property(${name} LABELS labels)
    if ("script" IN_LIST labels)
        continue()
    endif()
    if (NOT TARGET test_${name})
        message(FATAL_ERROR "add_test(NAME ${name}) has no test_${name} target: name the test after its executable")
    endif()
    list(APPEND FARPLANEUI_TEST_TARGETS test_${name})
endforeach()
add_custom_target(tests DEPENDS ${FARPLANEUI_TEST_TARGETS})
