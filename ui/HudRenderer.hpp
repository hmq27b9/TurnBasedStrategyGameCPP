//ui/HudRenderer.hpp
#pragma once
#include "core/Battle.hpp"
#include "raylib.h"
#include <vector>

class HudRenderer {
public:
    void draw(const Battle& b, int selectedId) const;
    // `moveTiles` = the scene's cached reachable set for the selected unit.
    void drawHoverPreview(const Battle& b, int selectedId,
                          const std::vector<TilePos>& moveTiles,
                          int hoverGx, int hoverGy) const;
};
