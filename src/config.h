#pragma once
#include <string>

namespace Config {

extern std::string selected_character;
extern float       opacity;
extern int         window_x;
extern int         window_y;
extern int         window_w;
extern int         window_h;

void load();
void save();

} // namespace Config
