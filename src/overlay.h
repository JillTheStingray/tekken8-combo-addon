#pragma once
#include <reshade.hpp>

namespace Overlay {

// Called from reshade_overlay event. ImGui context is already current.
void draw(reshade::api::effect_runtime* runtime);

// Toggle visibility
extern bool g_visible;

} // namespace Overlay
