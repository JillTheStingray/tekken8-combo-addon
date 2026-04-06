#pragma once
#include <string>

namespace CharacterSelect {

// Draws the character selector widget. Sets selected_slug when a character is picked.
// Returns true if the selection changed this frame.
bool draw(const std::string& current_slug, std::string& out_slug);

} // namespace CharacterSelect
