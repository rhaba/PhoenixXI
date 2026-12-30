/**
 * Farplane UI - the traffic with the server (sent and received a second, and the connection's quality), in place of the
 * game's own readout (nativeui.hpp hides it while this is on). READ ONLY: the game's own numbers (netreadout.hpp).
 */
#include "common.hpp"
#include "../cfgui.hpp"
#include "../ember.hpp"
#include "../gamecode.hpp"
#include "../netreadout.hpp"
#include "../usability/usab_host.hpp"

#include <algorithm>
#include <cmath>

namespace farplaneui
{
    namespace
    {
        // 1080p sizes at a scale of 1. The columns are fixed, so the numbers don't push each other about.
        constexpr float kFontPx = 13.0f, kPadX = 10.0f, kDot = 8.0f, kDotGap = 6.0f, kQualityW = 42.0f, kLabelW = 13.0f, kNumberW = 40.0f, kRadius = 8.0f;
    } // namespace

    // Read in Frame, so the game's readout is only hidden (Native UI) while this runs and knows where the numbers are.
    void NetworkModule::Frame(Context& ctx)
    {
        if (draw_ == 0)
            draw_ = gamecode::FindOnce(netreadout::kDraw);
        ctx.networkOn = show_ && draw_ != 0;
        traffic_      = show_ ? netreadout::Read(gamecode::MemoryReader{}, draw_) : std::nullopt;
    }

    void NetworkModule::Render(Context& ctx, host::Gui* gui)
    {
        if (!traffic_ || mod::Zoning(ctx) || mod::GameInterfaceHidden() == 1)
            return;
        const float screen = ctx.layout.screenH / 1080.0f;
        float x = 0, y = 0, w = 0, h = 0;
        if (!ember::usab::host::PanelPx("network", screen, x, y, w, h))
            return;
        const float u = ember::usab::host::DrawScale("network", screen);
        auto fl       = [u](float logical) { return std::floor(logical * u); };
        const auto& t = ember::T();
        const auto level = netreadout::LevelOf(traffic_->quality);
        const auto& tint = level == netreadout::Level::Good ? t.ok : level == netreadout::Level::Fair ? t.amber : t.bad;

        gui->SetNextWindowPos(ImVec2(0, 0), ImGuiCond_Always);
        gui->SetNextWindowSize(ImVec2(ctx.layout.screenW, ctx.layout.screenH), ImGuiCond_Always);
        const ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoSavedSettings |
                                       ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoBringToFrontOnFocus |
                                       ImGuiWindowFlags_NoBackground;
        if (gui->Begin("##fpui_network", nullptr, flags))
        {
            gui->PushFont(nullptr, std::max(10.0f, fl(kFontPx)));
            ember::RoundRect(gui, ImVec2(x, y), ImVec2(w, h), t.glass, t.edge, std::max(1.0f, fl(kRadius)), 1.0f);
            float at       = x + fl(kPadX);
            const float dy = y + std::floor((h - fl(kDot)) * 0.5f), ty = y + std::floor((h - gui->GetTextLineHeight()) * 0.5f);
            ember::RoundRect(gui, ImVec2(at, dy), ImVec2(fl(kDot), fl(kDot)), tint, tint, fl(kDot) * 0.5f, 0.0f);
            at += fl(kDot + kDotGap);
            ember::Text(gui, ImVec2(at, ty), tint, (std::to_string(traffic_->quality) + "%").c_str());
            at += fl(kQualityW);
            const auto count = [&](const char* label, int32_t bytes) {
                ember::Text(gui, ImVec2(at, ty), t.muted, label);
                ember::Text(gui, ImVec2(at + fl(kLabelW), ty), t.ivory, netreadout::Short(bytes).c_str());
                at += fl(kLabelW + kNumberW);
            };
            count("S", traffic_->sent);
            count("R", traffic_->received);
            gui->PopFont();
        }
        gui->End();
    }

    void NetworkModule::Load(host::Config* cfg, const char* alias) { show_ = cfg->GetBool(alias, "network", "show", show_); }
    void NetworkModule::Save(host::Config* cfg, const char* alias) const { ui::SetB(cfg, alias, "network", "show", show_); }

    auto NetworkModule::Command(Context& ctx, const std::vector<std::string>& args) -> bool
    {
        const std::string a = args.empty() ? std::string("status") : ui::Lower(args[0]);
        if (a == "on" || a == "off")
        {
            show_ = a == "on";
            ctx.MarkDirty();
            ctx.Print(std::string("Network readout ") + (show_ ? "on." : "off: the game's own shows instead, while its main menu is open."));
        }
        else if (a == "status")
            ctx.Print(std::string("Network readout is ") + (show_ ? "on" : "off") + ". " +
                      (draw_ == 0  ? std::string("This client's code for it wasn't found, so the game's own shows.")
                       : traffic_ ? "Sent " + std::to_string(traffic_->sent) + " and received " + std::to_string(traffic_->received) +
                                        " bytes a second, quality " + std::to_string(traffic_->quality) + "%."
                                  : std::string("No numbers now.")));
        else
            ctx.Print("Usage: /fpui network [on|off|status]");
        return true;
    }

    void NetworkModule::RenderSettings(Context& ctx, host::Gui* gui)
    {
        cfg::Grid g(gui, ctx);
        g.Section("Network");
        if (g.Toggle("Show the network readout", "Bytes sent (S) and received (R) a second, and the connection's quality: green, yellow under 60%, red under "
                                                 "30%. Move it in /fpui edit. Off, the game shows its own while its main menu is open.", show_))
            ctx.MarkDirty();
        if (draw_ == 0)
            g.Info("Not available", "This client's code for it wasn't found, so the game's own readout shows.");
        g.Free();
    }
} // namespace farplaneui
