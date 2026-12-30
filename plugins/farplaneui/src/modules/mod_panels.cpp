/**
 * Farplane UI - the Panels settings page: each panel's Enabled switch in one list (panelswitch.hpp).
 */
#include "common.hpp"
#include "../panelswitch.hpp"

#include <cstring>

namespace farplaneui
{
    auto PanelsModule::Flag(const char* name) const -> bool*
    {
        for (const auto& m : *modules_)
            if (std::strcmp(m->Name(), name) == 0)
                return m->ShownFlag();
        return nullptr;
    }

    void PanelsModule::RenderSettings(Context& ctx, host::Gui* gui)
    {
        cfg::Grid g(gui, ctx);
        bool changed = false;
        for (const panelswitch::Switch& s : panelswitch::kSwitches)
            if (bool* on = Flag(s.module); on != nullptr)
                changed |= g.Toggle(s.label, s.about, *on);
        g.Info("Also", "In /fpui edit, the eye on a panel's label switches it too. A hidden panel leaves its place empty.");
        if (changed)
            ctx.MarkDirty();
    }
} // namespace farplaneui
