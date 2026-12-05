//controllers/gameOverController.hpp
#pragma once
#include "views/components/screenScaler.hpp"

enum class GameOverResult { None, Restart, Quit };

// Game-over screen input: R / ESC / clicking the two buttons.
class GameOverController {
public:
    GameOverResult update(const screenScaler& sc);

    // Index of the button under the mouse (0 = new battle, 1 = quit), or -1.
    int hoveredButton(const screenScaler& sc) const;
};
