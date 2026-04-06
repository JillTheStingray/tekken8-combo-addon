// Tekken 8 Combo Overlay — ReShade Addon
// Renders an in-game combo browser using ImGui via the ReShade Addon API.
//
// Installation:
//   1. Copy tekken8-combo-addon.addon64 to {Tekken8Dir}\reshade-addons\
//   2. Copy tekken8-combo-addon-assets\ folder next to the .addon64
//   3. Launch Tekken 8 — press F10 in-game to toggle the overlay

#define IMGUI_DISABLE_DEFAULT_ALLOCATORS
#include <reshade.hpp>
#include <reshade_events.hpp>
#include <imgui.h>
#include "combo_data.h"
#include "texture_manager.h"
#include "overlay.h"
#include "config.h"

#include <windows.h>
#include <filesystem>

// ── Module handle (captured in DllMain for asset path resolution) ─────────
static HMODULE g_hModule = nullptr;

// ── Resolve the addon's asset directory ──────────────────────────────────
static std::wstring get_addon_assets_dir() {
    wchar_t path[MAX_PATH] = {};
    GetModuleFileNameW(g_hModule, path, MAX_PATH);
    std::filesystem::path p{ path };
    return (p.parent_path() / "tekken8-combo-addon-assets").wstring();
}

// ── ReShade event handlers ────────────────────────────────────────────────
static void on_init_device(reshade::api::device* device) {
    Config::load();

    // Set the initial selected slug from persisted config
    if (!Config::selected_character.empty()) {
        auto it = CHARACTER_SLUGS.find(Config::selected_character);
        if (it != CHARACTER_SLUGS.end())
            Overlay::g_visible = false; // will be set by user pressing F10
    }

    // Upload all textures to the GPU
    TextureManager::init(device, get_addon_assets_dir());

    // Load combo data (reads combo-cache.json or starts WinHTTP scrape)
    ComboData::load_cache();
}

static void on_destroy_device(reshade::api::device* device) {
    Config::save();
    TextureManager::destroy_all(device);
}

static void on_reshade_overlay(reshade::api::effect_runtime* runtime) {
    // Set ImGui context to the one provided by ReShade, then draw our UI.
    // We compiled ImGui into this DLL, so we must set the context explicitly
    // to avoid using a stale/nullptr context.
    ImGui::SetCurrentContext(static_cast<ImGuiContext*>(runtime->get_private_data<ImGuiContext>()));
    Overlay::draw(runtime);
}

// ── Required ReShade addon exports ───────────────────────────────────────
extern "C" __declspec(dllexport) const char* NAME        = "Tekken 8 Combo Overlay";
extern "C" __declspec(dllexport) const char* DESCRIPTION = "In-game combo browser with SVG notation. Press F10 to toggle.";

extern "C" __declspec(dllexport) bool ReShadeAddonInit(
    reshade::api::addon_info* /*info*/,
    reshade::api::reshade_interface* /*reshade*/)
{
    reshade::register_event<reshade::addon_event::init_device>(on_init_device);
    reshade::register_event<reshade::addon_event::destroy_device>(on_destroy_device);
    reshade::register_event<reshade::addon_event::reshade_overlay>(on_reshade_overlay);
    return true;
}

extern "C" __declspec(dllexport) void ReShadeAddonUninit(
    reshade::api::addon_info* /*info*/,
    reshade::api::reshade_interface* /*reshade*/)
{
    reshade::unregister_event<reshade::addon_event::init_device>(on_init_device);
    reshade::unregister_event<reshade::addon_event::destroy_device>(on_destroy_device);
    reshade::unregister_event<reshade::addon_event::reshade_overlay>(on_reshade_overlay);
}

// ── DLL entry point ───────────────────────────────────────────────────────
BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID /*reserved*/) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_hModule = hModule;
        DisableThreadLibraryCalls(hModule);
    }
    return TRUE;
}
