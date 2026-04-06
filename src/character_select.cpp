#include "character_select.h"
#include "combo_data.h"
#include <imgui.h>
#include <algorithm>

namespace CharacterSelect {

bool draw(const std::string& current_slug, std::string& out_slug) {
    bool changed = false;

    // Search box
    static char search_buf[64] = {};
    ImGui::SetNextItemWidth(-1);
    ImGui::InputTextWithHint("##charsearch", "Search character...", search_buf, sizeof(search_buf));
    std::string search_lo = search_buf;
    std::transform(search_lo.begin(), search_lo.end(), search_lo.begin(), ::tolower);

    ImGui::BeginChild("##charlist", ImVec2(0, 140), true,
        ImGuiWindowFlags_HorizontalScrollbar);

    // Collect and filter names
    std::vector<std::string> filtered;
    for (auto& name : CHARACTER_NAMES) {
        std::string name_lo = name;
        std::transform(name_lo.begin(), name_lo.end(), name_lo.begin(), ::tolower);
        if (search_lo.empty() || name_lo.find(search_lo) != std::string::npos)
            filtered.push_back(name);
    }

    // Render as a grid (4 columns)
    const int cols = 4;
    if (ImGui::BeginTable("##chartable", cols, ImGuiTableFlags_SizingStretchSame)) {
        for (auto& name : filtered) {
            ImGui::TableNextColumn();
            auto slug_it = CHARACTER_SLUGS.find(name);
            std::string slug = (slug_it != CHARACTER_SLUGS.end()) ? slug_it->second : "";
            bool is_selected = (slug == current_slug);
            if (is_selected) {
                ImGui::PushStyleColor(ImGuiCol_Button,        ImVec4(0.55f, 0.38f, 0.08f, 0.90f));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.70f, 0.50f, 0.10f, 1.00f));
            } else {
                ImGui::PushStyleColor(ImGuiCol_Button,        ImVec4(1,1,1,0.05f));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(1,1,1,0.12f));
            }
            if (ImGui::Button(name.c_str(), ImVec2(-1, 0))) {
                out_slug = slug;
                changed  = true;
            }
            ImGui::PopStyleColor(2);
        }
        ImGui::EndTable();
    }

    ImGui::EndChild();
    return changed;
}

} // namespace CharacterSelect
