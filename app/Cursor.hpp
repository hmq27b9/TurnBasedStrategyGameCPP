//app/Cursor.hpp
#pragma once
#include "core/Battle.hpp"
#include "ui/Viewport.hpp"

// Grid cursor in MAP coordinates; movement is screen-relative so it stays
// intuitive under view rotation. Shared by the deploy and battle scenes.
struct Cursor {
    int gx = -1, gy = -1;

    bool valid() const { return gx >= 0 && gy >= 0; }
    // If out of bounds: first living player unit, else map centre.
    void ensureInBounds(const Battle& b);
    void move(const Viewport& vp, const Battle& b, int screenDx, int screenDy);
    // Snaps to the tile under the pointer; false if the pointer is off-map.
    bool trackPointer(const Viewport& vp, float px, float py);
};
