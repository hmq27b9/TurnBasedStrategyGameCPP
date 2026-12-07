//ui/widgets/Button.hpp
#pragma once
#include "raylib.h"

// Filled rectangle + gold/sky outline + centred label. The caller decides
// the rectangle (so a hover "grow" is just a bigger rect).
void drawButton(Rectangle r, const char* label, bool hovered, int fontSize = 20);
