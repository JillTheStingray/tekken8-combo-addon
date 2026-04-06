#pragma once
#include <string>
#include <cstdint>
#include <imgui.h>
#include <reshade.hpp>

namespace TextureManager {

// Must be called from init_device event — uploads all PNGs to GPU
void init(reshade::api::device* device, const std::wstring& assets_dir);

// Must be called from destroy_device event
void destroy_all(reshade::api::device* device);

// Returns the ImTextureID for a given slug, or nullptr if not loaded
ImTextureID get_texture_id(const std::string& slug);

// Returns the pixel dimensions of a loaded texture (for aspect-ratio-correct display)
bool get_texture_size(const std::string& slug, uint32_t& out_w, uint32_t& out_h);

} // namespace TextureManager
