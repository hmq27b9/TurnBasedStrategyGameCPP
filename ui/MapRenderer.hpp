//ui/MapRenderer.hpp
#pragma once
#include "core/Map.hpp"
#include "ui/Viewport.hpp"
#include "raylib.h"

class MapRenderer {
public:
    // hoverGx/hoverGy = -1 means "no cursor"; a cursor outline is drawn only
    // when both are >= 0 and inside the map.
    void draw(const Map& m, const Viewport& vp, int cursorGx = -1, int cursorGy = -1) const;

private:
    Color terrainColor(Terrain t) const;
    void  drawCursor(const Viewport& vp, int gx, int gy) const;
};
