/**
 * Farplane UI - when the tour card, the editor and the pop-ups may take the player's keys and mouse: only while they can be
 * seen. In a cutscene, on the map and at the title screen they stay open but aren't drawn, and the game needs its input.
 * Headless: tools/test_overlaykeys.cpp includes this without Ashita.
 */
#ifndef FARPLANEUI_OVERLAYKEYS_HPP_INCLUDED
#define FARPLANEUI_OVERLAYKEYS_HPP_INCLUDED
#pragma once

namespace farplaneui::ember::usab
{
    // `drawn`: FarplaneUI is on the screen. `typing`: the chat's input line is open. `open`: something that uses the key is.
    constexpr auto TakesKeys(bool drawn, bool typing, bool open) -> bool
    {
        return drawn && !typing && open;
    }

    // The mouse as nobody's: nowhere, no button, no wheel. For a frame that isn't drawn.
    template <class Input>
    void DropMouse(Input& in)
    {
        in.mouse.x = in.mouse.y = -1.0f;
        in.mouseDown = in.mouseClicked = in.mouseReleased = false;
        in.wheel = 0.0f;
    }
} // namespace farplaneui::ember::usab

#endif // FARPLANEUI_OVERLAYKEYS_HPP_INCLUDED
