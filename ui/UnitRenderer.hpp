//ui/UnitRenderer.hpp
#pragma once
#include "core/Battle.hpp"
#include "ui/Viewport.hpp"
#include <vector>

class UnitRenderer {
public:
    // selectedId = -1 for none. `moveTiles` is the already-computed set of
    // tiles to highlight for the selected unit (empty = no highlight); the
    // scene owns that cache, the renderer only paints it.
    void draw(const Battle& b, const Viewport& vp,
              int selectedId, const std::vector<TilePos>& moveTiles) const;
};
