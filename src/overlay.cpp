#include "overlay.h"
#include "combo_data.h"
#include "notation_parser.h"
#include "texture_manager.h"
#include "character_select.h"
#include "config.h"
#include <imgui.h>
#include <algorithm>
#include <unordered_map>
#include <string>
#include <cctype>

namespace Overlay {

bool g_visible = false;

// ── Per-combo parsed token cache ──────────────────────────────────────────
static std::unordered_map<std::string, std::vector<NotationToken>> s_parsed_cache;
static std::string s_selected_slug;

// ── Filter state ──────────────────────────────────────────────────────────
static char  s_search[128]   = {};
static bool  s_filter_heat   = false;
static bool  s_filter_wall   = false;
static bool  s_filter_rage   = false;
static bool  s_filter_ch     = false;
static int   s_sort_mode     = 0; // 0=default, 1=damage, 2=hits

// ── Badge colour lookup ───────────────────────────────────────────────────
static ImVec4 badge_color(BadgeColor c) {
    switch (c) {
        case BadgeColor::Wall:    return ImVec4(0.00f, 0.60f, 0.30f, 0.85f); // green
        case BadgeColor::Heat:    return ImVec4(0.75f, 0.15f, 0.10f, 0.85f); // red
        case BadgeColor::Move:    return ImVec4(0.10f, 0.60f, 0.60f, 0.85f); // teal
        case BadgeColor::Counter: return ImVec4(0.70f, 0.50f, 0.05f, 0.85f); // amber
        case BadgeColor::Rage:    return ImVec4(0.55f, 0.10f, 0.75f, 0.85f); // purple
        case BadgeColor::Char:
        default:                  return ImVec4(0.70f, 0.35f, 0.00f, 0.85f); // orange
    }
}

// ── Compute display size for a texture at a fixed height ─────────────────
static ImVec2 compute_img_size(const std::string& slug, float target_h) {
    uint32_t w = 0, h = 0;
    if (TextureManager::get_texture_size(slug, w, h) && h > 0)
        return ImVec2(target_h * ((float)w / (float)h), target_h);
    return ImVec2(target_h, target_h); // fallback square
}

// ── Draw a colored badge pill ─────────────────────────────────────────────
static void draw_badge(const std::string& value, BadgeColor color) {
    ImVec4 col  = badge_color(color);
    ImVec4 colH = ImVec4(col.x * 1.2f, col.y * 1.2f, col.z * 1.2f, col.w);
    ImGui::PushStyleColor(ImGuiCol_Button,        col);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, colH);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,  col);
    ImGui::PushStyleColor(ImGuiCol_Text,          ImVec4(1,1,1,1));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 4.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,  ImVec2(5, 1));

    // Use button but never actually clickable (disabled)
    std::string id = "##badge_" + value;
    ImGui::SmallButton(value.c_str());

    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(4);
}

// ── Draw notation tokens for one combo ───────────────────────────────────
static void draw_notation(const std::string& combo_id, const std::string& notation) {
    // Get or parse tokens
    auto it = s_parsed_cache.find(combo_id);
    if (it == s_parsed_cache.end()) {
        s_parsed_cache[combo_id] = NotationParser::parse(notation);
        it = s_parsed_cache.find(combo_id);
    }
    const auto& tokens = it->second;

    const float IMG_H = 20.0f;
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(2, 0));

    bool first = true;
    for (auto& tok : tokens) {
        if (!first) ImGui::SameLine(0, 2);
        first = false;

        switch (tok.type) {
        case TokenType::Image: {
            ImTextureID tid = TextureManager::get_texture_id(tok.slug);
            if (tid) {
                ImVec2 sz = compute_img_size(tok.slug, IMG_H);
                ImGui::Image(tid, sz);
            } else {
                // Fallback text in dim colour
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,0.4f));
                ImGui::Text("[%s]", tok.slug.c_str());
                ImGui::PopStyleColor();
            }
            break;
        }
        case TokenType::Badge:
            draw_badge(tok.value, tok.color);
            break;
        case TokenType::Separator: {
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,0.3f));
            // Use the follow arrow texture if available, else text
            ImTextureID tid = TextureManager::get_texture_id("follow");
            if (tid) {
                ImVec2 sz = compute_img_size("follow", IMG_H * 0.85f);
                ImGui::Image(tid, sz);
            } else {
                ImGui::Text("\xe2\x96\xba");
            }
            ImGui::PopStyleColor();
            break;
        }
        case TokenType::Text:
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,0.55f));
            ImGui::TextUnformatted(tok.value.c_str());
            ImGui::PopStyleColor();
            break;
        }
    }

    ImGui::PopStyleVar();
}

// ── Style helpers ─────────────────────────────────────────────────────────
static void push_dark_style() {
    ImGui::PushStyleColor(ImGuiCol_WindowBg,      ImVec4(0.04f, 0.04f, 0.06f, 0.92f));
    ImGui::PushStyleColor(ImGuiCol_TitleBgActive,  ImVec4(0.55f, 0.38f, 0.08f, 1.00f));
    ImGui::PushStyleColor(ImGuiCol_TitleBg,        ImVec4(0.15f, 0.10f, 0.02f, 1.00f));
    ImGui::PushStyleColor(ImGuiCol_ScrollbarBg,    ImVec4(0,0,0,0));
    ImGui::PushStyleColor(ImGuiCol_ScrollbarGrab,  ImVec4(0.55f, 0.38f, 0.08f, 0.6f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg,        ImVec4(1,1,1,0.07f));
    ImGui::PushStyleColor(ImGuiCol_Header,         ImVec4(1,1,1,0.08f));
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered,  ImVec4(0.55f, 0.38f, 0.08f, 0.5f));
    ImGui::PushStyleColor(ImGuiCol_Separator,      ImVec4(1,1,1,0.08f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 8.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 1.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 4.0f);
}
static void pop_dark_style() {
    ImGui::PopStyleVar(3);
    ImGui::PopStyleColor(9);
}

// ── Tag filter helpers ────────────────────────────────────────────────────
static void filter_chip(const char* label, bool& active, ImVec4 col) {
    ImVec4 bg  = active ? col : ImVec4(col.x*0.3f, col.y*0.3f, col.z*0.3f, 0.5f);
    ImVec4 bgH = ImVec4(col.x*0.9f, col.y*0.9f, col.z*0.9f, 0.8f);
    ImGui::PushStyleColor(ImGuiCol_Button,        bg);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, bgH);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,  col);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 10.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,  ImVec2(8, 2));
    std::string id = std::string("##chip_") + label;
    if (ImGui::SmallButton(label)) active = !active;
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(3);
}

// ── Tag label badge (info only, not clickable) ────────────────────────────
static void tag_label(const std::string& tag) {
    ImVec4 col;
    if (tag == "Heat")   col = ImVec4(0.75f,0.15f,0.10f,0.7f);
    else if (tag == "Wall" || tag == "WB!" || tag == "W!")
                         col = ImVec4(0.05f,0.35f,0.75f,0.7f);
    else if (tag == "Rage") col = ImVec4(0.55f,0.10f,0.75f,0.7f);
    else if (tag == "CH")   col = ImVec4(0.70f,0.50f,0.05f,0.7f);
    else                    col = ImVec4(1,1,1,0.12f);

    ImGui::PushStyleColor(ImGuiCol_Button,        col);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, col);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,  col);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 3.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,  ImVec2(4, 0));
    ImGui::SmallButton(tag.c_str());
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(3);
}

// ── Check if a combo matches active filters ───────────────────────────────
static bool passes_filters(const Combo& c) {
    // Search query
    if (s_search[0]) {
        std::string q = s_search;
        std::transform(q.begin(), q.end(), q.begin(), ::tolower);
        std::string notation_lo = c.notation;
        std::transform(notation_lo.begin(), notation_lo.end(), notation_lo.begin(), ::tolower);
        std::string notes_lo = c.notes;
        std::transform(notes_lo.begin(), notes_lo.end(), notes_lo.begin(), ::tolower);
        if (notation_lo.find(q) == std::string::npos && notes_lo.find(q) == std::string::npos)
            return false;
    }
    // Tag filters
    auto has_tag = [&](const std::string& t) {
        return std::any_of(c.tags.begin(), c.tags.end(),
            [&](const std::string& ct){ return ct == t; });
    };
    if (s_filter_heat && !has_tag("Heat")) return false;
    if (s_filter_wall && !has_tag("Wall")) return false;
    if (s_filter_rage && !has_tag("Rage")) return false;
    if (s_filter_ch   && !has_tag("CH"))   return false;
    return true;
}

// ── Main draw function ────────────────────────────────────────────────────
void draw(reshade::api::effect_runtime* /*runtime*/) {
    // F10 toggle
    if (ImGui::IsKeyPressed(ImGuiKey_F10, false))
        g_visible = !g_visible;

    if (!g_visible) return;

    push_dark_style();

    // Restore last window position/size from config on first use
    ImGui::SetNextWindowSize(ImVec2((float)Config::window_w, (float)Config::window_h),
        ImGuiCond_Once);
    ImGui::SetNextWindowPos(ImVec2((float)Config::window_x, (float)Config::window_y),
        ImGuiCond_Once);
    ImGui::SetNextWindowBgAlpha(Config::opacity);

    if (ImGui::Begin("Tekken 8 Combos##t8addon", &g_visible,
            ImGuiWindowFlags_NoCollapse)) {

        // ── Character selector ──────────────────────────────────────────
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.91f, 0.63f, 0.12f, 1.0f));
        ImGui::TextUnformatted("SELECT CHARACTER");
        ImGui::PopStyleColor();

        std::string new_slug = s_selected_slug;
        if (CharacterSelect::draw(s_selected_slug, new_slug) && new_slug != s_selected_slug) {
            s_selected_slug = new_slug;
            s_parsed_cache.clear(); // clear token cache on character change
            // Persist selection
            for (auto& [name, slug] : CHARACTER_SLUGS)
                if (slug == s_selected_slug) { Config::selected_character = name; break; }
            Config::save();
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        if (s_selected_slug.empty()) {
            ImGui::TextDisabled("Pick a character above to load combos.");
        } else {
            // ── Filter bar ──────────────────────────────────────────────
            ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - 60);
            ImGui::InputTextWithHint("##search", "Search combos...", s_search, sizeof(s_search));
            ImGui::SameLine();
            // Sort dropdown
            const char* sort_labels[] = { "Default", "Damage", "Hits" };
            ImGui::SetNextItemWidth(60);
            ImGui::Combo("##sort", &s_sort_mode, sort_labels, 3);

            ImGui::Spacing();
            // Tag chips
            filter_chip("Heat", s_filter_heat, ImVec4(0.75f,0.15f,0.10f,0.85f));
            ImGui::SameLine(0, 4);
            filter_chip("Wall", s_filter_wall, ImVec4(0.05f,0.35f,0.75f,0.85f));
            ImGui::SameLine(0, 4);
            filter_chip("Rage", s_filter_rage, ImVec4(0.55f,0.10f,0.75f,0.85f));
            ImGui::SameLine(0, 4);
            filter_chip("CH",   s_filter_ch,   ImVec4(0.70f,0.50f,0.05f,0.85f));

            // ── Combo loading status ────────────────────────────────────
            const auto& combos = ComboData::get_combos(s_selected_slug);
            if (ComboData::g_scraping.load()) {
                ImGui::SameLine(0, 16);
                ImGui::TextDisabled("  %s", ComboData::g_scrape_status.c_str());
            }

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            // ── Filter + sort ───────────────────────────────────────────
            std::vector<const Combo*> filtered;
            filtered.reserve(combos.size());
            for (auto& c : combos)
                if (passes_filters(c)) filtered.push_back(&c);

            if (s_sort_mode == 1)
                std::sort(filtered.begin(), filtered.end(),
                    [](const Combo* a, const Combo* b){ return b->damage < a->damage; });
            else if (s_sort_mode == 2)
                std::sort(filtered.begin(), filtered.end(),
                    [](const Combo* a, const Combo* b){ return b->hits < a->hits; });

            // Count line
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,0.35f));
            ImGui::Text("%zu of %zu combos", filtered.size(), combos.size());
            ImGui::PopStyleColor();
            ImGui::Spacing();

            // ── Combo list ──────────────────────────────────────────────
            ImGui::BeginChild("##combolist", ImVec2(0, 0), false,
                ImGuiWindowFlags_HorizontalScrollbar);

            for (auto* c : filtered) {
                ImGui::PushID(c->id.c_str());

                // Card background
                ImVec2 card_min = ImGui::GetCursorScreenPos();
                float  card_w   = ImGui::GetContentRegionAvail().x;

                ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(1,1,1,0.03f));
                ImGui::BeginChild(("##card_" + c->id).c_str(),
                    ImVec2(card_w, 0), true,
                    ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

                // Notation row
                draw_notation(c->id, c->notation);
                ImGui::Spacing();

                // Stats row
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,0.55f));
                if (c->damage > 0) {
                    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.91f,0.63f,0.12f,1.f));
                    ImGui::Text("DMG %d", c->damage);
                    ImGui::PopStyleColor();
                    ImGui::SameLine(0, 8);
                }
                if (c->hits > 0) {
                    ImGui::Text("%d hits", c->hits);
                    ImGui::SameLine(0, 8);
                }
                // Tags
                for (auto& tag : c->tags) {
                    tag_label(tag);
                    ImGui::SameLine(0, 4);
                }
                // Version + creator (pushed right)
                if (!c->version.empty()) {
                    ImGui::SameLine();
                    float avail = ImGui::GetContentRegionAvail().x;
                    std::string info = c->version;
                    if (!c->creator.empty()) info += " by " + c->creator;
                    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + avail
                        - ImGui::CalcTextSize(info.c_str()).x - 4);
                    ImGui::TextDisabled("%s", info.c_str());
                }
                ImGui::PopStyleColor();

                // Notes
                if (!c->notes.empty()) {
                    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,1,0.35f));
                    ImGui::SetNextItemWidth(-1);
                    ImGui::TextUnformatted(c->notes.c_str());
                    ImGui::PopStyleColor();
                }

                ImGui::EndChild();
                ImGui::PopStyleColor(); // ChildBg
                ImGui::Spacing();
                ImGui::PopID();
            }

            ImGui::EndChild(); // combolist
        } // if selected slug

        // Save window position/size to config every frame (cheap)
        auto pos = ImGui::GetWindowPos();
        auto sz  = ImGui::GetWindowSize();
        Config::window_x = (int)pos.x; Config::window_y = (int)pos.y;
        Config::window_w = (int)sz.x;  Config::window_h = (int)sz.y;
    }
    ImGui::End();

    pop_dark_style();
}

} // namespace Overlay
