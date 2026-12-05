//views/components/hudView.hpp
#pragma once
#include "controllers/battleSession.hpp"
#include "raylib.h"

class hudView {
public:
    void draw(const BattleSession& s) const;
    void drawHoverPreview(const BattleSession& s, int hoverGx, int hoverGy) const;
};
