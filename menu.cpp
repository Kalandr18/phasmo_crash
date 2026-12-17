#include "menu.h"
#include "photon.h"
#include <imgui.h>

namespace menu {
    static bool s_open = true;
    void toggle() { s_open = !s_open; }
    bool visible() { return s_open; }

    void draw() {
        if (!s_open) return;
        ImGui::SetNextWindowSize({ 420, 360 }, ImGuiCond_FirstUseEver);
        ImGui::Begin("phasmo // crash v3  -  absolute ollie, built by olivia",
                     &s_open, ImGuiWindowFlags_NoCollapse);

        ImGui::TextColored({1.f,0.3f,0.4f,1.f}, "status");
        ImGui::Separator();
        bool ready = photon::ready();
        int me = ready ? photon::local_actor_number() : -1;
        bool master = ready && photon::is_master_client();
        ImGui::Text("photon : %s", ready ? "wired" : "resolving...");
        ImGui::Text("actor  : %d", me);
        ImGui::Text("master : %s", master ? "yes" : "no");

        ImGui::Dummy({0, 8});
        ImGui::TextColored({1.f,0.3f,0.4f,1.f}, "lobby");
        ImGui::Separator();

        ImGui::PushStyleColor(ImGuiCol_Button,        {0.55f,0.08f,0.14f,1.f});
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, {0.85f,0.12f,0.20f,1.f});
        ImGui::PushStyleColor(ImGuiCol_ButtonActive,  {1.00f,0.16f,0.24f,1.f});
        if (ImGui::Button("CRASH V3  -  close game on every other player", {-1, 48}))
            photon::crash_all_others();
        ImGui::PopStyleColor(3);

        ImGui::Dummy({0, 4});
        ImGui::TextDisabled("hotkey: INSERT toggles menu");
        ImGui::TextDisabled("payload: RaiseEvent flood + master CloseConnection fallback");

        ImGui::Dummy({0, 8});
        ImGui::TextColored({0.6f,0.8f,1.f,1.f}, "absolute ollie, built by olivia");
        ImGui::TextDisabled("discord.gg/ojailbreaks");

        ImGui::End();
    }
}