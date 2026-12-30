/**
 * Farplane UI - which saved panel places belong to which dock layout. Each dock layout has its own set: the one in use is
 * saved as "layout.<panel>.*" with its name in kDockKey, the others as the same keys behind DockPrefix().
 * Headless: tools/test_dockplaces.cpp includes this without Ashita.
 */
#ifndef FARPLANEUI_DOCK_PLACES_HPP_INCLUDED
#define FARPLANEUI_DOCK_PLACES_HPP_INCLUDED
#pragma once

#include "../docklayout.hpp"

#include <cmath>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>

namespace farplaneui::ember::usab::dockplaces
{
    using Kv = std::map<std::string, std::string>;

    // The dock layout the plain "layout.<panel>.*" keys are for. Files up to 3.34 have none.
    inline constexpr const char* kDockKey = "layout.dockLayout";

    inline auto DockPrefix(DockLayout layout) -> std::string { return std::string("dock.") + DockLayoutName(layout) + "."; }

    // A dock panel's stock place, top and bottom edge in 1080p logical px, as 3.34 had it: the UI scale left it alone.
    struct Stock
    {
        std::string id;
        float top    = 0.0f;
        float bottom = 0.0f;
    };

    inline void AddSet(Kv& out, DockLayout layout, const Kv& places)
    {
        for (const auto& [key, value] : places)
            out[DockPrefix(layout) + key] = value;
    }

    inline auto HasSet(const Kv& in, DockLayout layout) -> bool
    {
        const std::string prefix = DockPrefix(layout);
        const auto it            = in.lower_bound(prefix);
        return it != in.end() && it->first.compare(0, prefix.size(), prefix) == 0;
    }

    inline auto Set(const Kv& in, DockLayout layout) -> Kv
    {
        const std::string prefix = DockPrefix(layout);
        Kv out;
        for (auto it = in.lower_bound(prefix); it != in.end() && it->first.compare(0, prefix.size(), prefix) == 0; ++it)
            out[it->first.substr(prefix.size())] = it->second;
        return out;
    }

    inline auto DropPanel(Kv& places, const std::string& id) -> void
    {
        const std::string prefix = "layout." + id + ".";
        for (auto it = places.lower_bound(prefix); it != places.end() && it->first.compare(0, prefix.size(), prefix) == 0;)
            it = places.erase(it);
    }

    // True when an old file's place for a dock panel can be one the plugin gave it, rather than one the player chose. Both
    // layouts moved and sized the panels sideways with the party, and kept their tops and bottoms at the dock's. In Modern
    // the party alone stood elsewhere: its top moved with its rows. A file written in Modern can still hold its Ember place.
    inline auto StockPlaced(const Kv& places, const Stock& panel, const std::vector<Stock>& stock) -> bool
    {
        const auto read = [&](const char* key) {
            const auto it = places.find("layout." + panel.id + "." + key);
            return it != places.end() ? static_cast<float>(std::atof(it->second.c_str())) : 0.0f;
        };
        const float top = read("y"), bottom = top + read("h");
        const auto close = [](float a, float b) { return std::fabs(a - b) <= 1.5f; }; // places are saved rounded
        if (panel.id == "party" && close(bottom, panel.bottom))
            return true;
        for (const Stock& other : stock)
            if (other.id != "party" && close(top, other.top) && close(bottom, other.bottom))
                return true;
        return false;
    }

    // The "layout.<panel>.*" keys alone: a session file also holds the display settings, the side rail and more.
    inline auto PanelKeys(const Kv& in) -> Kv
    {
        const std::string prefix = "layout.";
        Kv out;
        for (const auto& [key, value] : in)
            if (key.compare(0, prefix.size(), prefix) == 0 && key.find('.', prefix.size()) != std::string::npos)
                out[key] = value;
        return out;
    }

    // The places `in` holds for `wanted`. `current` is the dock layout in use, and `stock` its dock panels' own places: they
    // sort out a file from 3.34 or earlier, which held one set for both. The panels outside the dock worked in both layouts,
    // so both get those. The dock panels' places never worked in Modern: they are Ember's alone, and when the file was
    // written in Modern, only the ones the player must have chosen. `uiScaled` is a UI scale other than 1: the dock is laid
    // out at it now, so Ember's old stock places are not where its panels go, and would look chosen too.
    inline auto PlacesFor(const Kv& in, DockLayout wanted, DockLayout current, const std::vector<Stock>& stock, bool uiScaled) -> Kv
    {
        if (const auto it = in.find(kDockKey); it != in.end())
            return it->second == DockLayoutName(wanted) ? PanelKeys(in) : Set(in, wanted);
        Kv out = PanelKeys(in);
        for (const Stock& panel : stock)
            if (wanted != DockLayout::Ember || ((uiScaled || current != DockLayout::Ember) && StockPlaced(in, panel, stock)))
                DropPanel(out, panel.id);
        return out;
    }
} // namespace farplaneui::ember::usab::dockplaces

#endif // FARPLANEUI_DOCK_PLACES_HPP_INCLUDED
