//ui/BoardRenderer.hpp
#pragma once
#include "ui/Display.hpp"
#include "core/World.hpp"
#include "raylib.h"
#include "core/Battle.hpp"
#include <vector>

class MapRenderer {
public:
    // hoverGx/hoverGy = -1 means "no cursor"; a cursor outline is drawn only
    // when both are >= 0 and inside the map.
    void draw(const Map& m, const Viewport& vp, int cursorGx = -1, int cursorGy = -1) const;

private:
    void  drawCursor(const Viewport& vp, int gx, int gy) const;
};

class UnitRenderer {
public:
    // selectedId = -1 for none. `moveTiles` is the already-computed set of
    // tiles to highlight for the selected unit (empty = no highlight); the
    // scene owns that cache, the renderer only paints it.
    void draw(const Battle& b, const Viewport& vp,
              int selectedId, const std::vector<TilePos>& moveTiles) const;
};
