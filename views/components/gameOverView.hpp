//views/components/gameOverView.hpp
#pragma once
#include "raylib.h"

// "GAME OVER" screen. Button layout lives here (logical coords, 1280x720
// frame) so the controller can hit-test against the same rectangles.
class gameOverView {
public:
    static Rectangle buttonRect(int index);   // 0 = NEW BATTLE, 1 = QUIT
    void draw(int hoveredButton) const;       // -1 = none hovered
};
