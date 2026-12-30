/**
 * Farplane UI - the open game menu's title and help text, in place of the two strips the game draws at the top left
 * (nativeui.hpp hides those while this is on). READ ONLY: the texts are read from the game's own windows (menustrip.hpp).
 */
#include "common.hpp"
#include "../cfgui.hpp"
#include "../chatparse.hpp"
#include "../ember.hpp"
#include "../gamecode.hpp"
#include "../menustrip.hpp"
#include "../usability/usab_host.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace farplaneui
{
    namespace
    {
        // 1080p sizes at a scale of 1.
        constexpr float kFontPx = 14.0f, kPadX = 12.0f, kPadY = 7.0f, kGap = 12.0f, kRadius = 8.0f;

        // The game's text as UTF-8, on one line: the panel wraps it itself.
        auto Plain(Context& ctx, const std::string& raw) -> std::string
        {
            std::string out;
            if (raw.empty())
                return out;
            for (const auto& line : chat::Decode(ctx.core->GetChatManager(), raw.c_str()))
            {
                const std::string s = chat::PlainText(line);
                if (!out.empty() && !s.empty())
                    out += ' ';
                out += s;
            }
            return out;
        }
    } // namespace

    // Read in Frame, so the strips are only hidden (Native UI) while this runs.
    void MenuHelpModule::Frame(Context& ctx)
    {
        ctx.menuHelpOn = show_;
        std::string title, help;
        if (show_)
            gamecode::ForEachWindow([&](const gamecode::Window& w) {
                const auto name = w.Name();
                if (std::strncmp(name.data(), "menu    titlewin", 16) == 0)
                    title = menustrip::Shown(gamecode::MemoryReader{}, w.owner, menustrip::kTitleTexts);
                else if (std::strncmp(name.data(), "menu    helpwind", 16) == 0)
                    help = menustrip::Shown(gamecode::MemoryReader{}, w.owner, menustrip::kHelpTexts);
            });
        if (title != rawTitle_)
            title_ = Plain(ctx, title), rawTitle_ = title;
        if (help != rawHelp_)
            help_ = Plain(ctx, help), rawHelp_ = help;
    }

    void MenuHelpModule::Render(Context& ctx, host::Gui* gui)
    {
        if (!show_ || (title_.empty() && help_.empty()) || mod::Zoning(ctx) || mod::GameInterfaceHidden() == 1 ||
            mod::hiddenMenus.HelpInPanel(::GetTickCount64()))
            return;
        const float screen = ctx.layout.screenH / 1080.0f;
        float x = 0, y = 0, w = 0, h = 0;
        if (!ember::usab::host::PanelPx("menuhelp", screen, x, y, w, h))
            return;
        const float u = ember::usab::host::DrawScale("menuhelp", screen);
        auto fl       = [u](float logical) { return std::floor(logical * u); };
        const auto& t = ember::T();

        gui->SetNextWindowPos(ImVec2(0, 0), ImGuiCond_Always);
        gui->SetNextWindowSize(ImVec2(ctx.layout.screenW, ctx.layout.screenH), ImGuiCond_Always);
        const ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoSavedSettings |
                                       ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoBringToFrontOnFocus |
                                       ImGuiWindowFlags_NoBackground;
        if (gui->Begin("##fpui_menuhelp", nullptr, flags))
        {
            gui->PushFont(nullptr, std::max(10.0f, fl(kFontPx)));
            const float titleW = title_.empty() ? 0.0f : std::ceil(gui->CalcTextSize(title_.c_str()).x);
            const float before = titleW > 0.0f && !help_.empty() ? titleW + fl(kGap) : titleW;
            // As wide as the text, up to the panel's width; longer help goes on under itself.
            const float room  = std::max(fl(120.0f), w - 2.0f * fl(kPadX) - before);
            const ImVec2 size = help_.empty() ? ImVec2(0, gui->GetTextLineHeight()) : gui->CalcTextSize(help_.c_str(), nullptr, false, room);
            const float boxW = std::ceil(before + size.x) + 2.0f * fl(kPadX), boxH = std::ceil(size.y) + 2.0f * fl(kPadY);
            x = menustrip::Beside(mod::GameWindowBoxes(ctx.layout.screenW, ctx.layout.screenH), x, y, boxW, boxH, fl(kGap), ctx.layout.screenW);
            ember::RoundRect(gui, ImVec2(x, y), ImVec2(boxW, boxH), t.glass, t.edge, std::max(1.0f, fl(kRadius)), 1.0f);
            const float tx = x + fl(kPadX), ty = y + fl(kPadY);
            if (!title_.empty())
                ember::Text(gui, ImVec2(tx, ty), t.amber, title_.c_str());
            if (!help_.empty())
            {
                gui->SetCursorScreenPos(ImVec2(tx + before, ty));
                gui->PushStyleColor(ImGuiCol_Text, ImVec4(t.ivory.r, t.ivory.g, t.ivory.b, t.ivory.a));
                gui->PushTextWrapPos(gui->GetCursorPosX() + room + 1.0f);
                gui->TextUnformatted(help_.c_str());
                gui->PopTextWrapPos();
                gui->PopStyleColor();
            }
            gui->PopFont();
        }
        gui->End();
    }

    void MenuHelpModule::Load(host::Config* cfg, const char* alias) { show_ = cfg->GetBool(alias, "menuhelp", "show", show_); }
    void MenuHelpModule::Save(host::Config* cfg, const char* alias) const { ui::SetB(cfg, alias, "menuhelp", "show", show_); }

    auto MenuHelpModule::Command(Context& ctx, const std::vector<std::string>& args) -> bool
    {
        const std::string a = args.empty() ? std::string("status") : ui::Lower(args[0]);
        if (a == "on" || a == "off")
        {
            show_ = a == "on";
            ctx.MarkDirty();
            ctx.Print(std::string("Menu help ") + (show_ ? "on." : "off: the game's own title and help strips show instead."));
        }
        else if (a == "status")
            ctx.Print(std::string("Menu help is ") + (show_ ? "on" : "off") + ". Title: " + (title_.empty() ? "none" : title_) + ". Help: " + (help_.empty() ? "none" : help_) +
                      (mod::hiddenMenus.HelpInPanel(::GetTickCount64()) ? ". The menu's own panel shows them." : ""));
        else
            ctx.Print("Usage: /fpui menuhelp [on|off|status]");
        return true;
    }

    void MenuHelpModule::RenderSettings(Context& ctx, host::Gui* gui)
    {
        cfg::Grid g(gui, ctx);
        g.Section("Menu help");
        if (g.Toggle("Show menu help", "The open game menu's title and what the chosen line does, at the top left. Move it in /fpui edit. "
                                       "Off, the game shows its own strips there.", show_))
            ctx.MarkDirty();
        g.Free();
    }
} // namespace farplaneui
