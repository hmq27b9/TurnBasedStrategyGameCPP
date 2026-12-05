//controllers/cursorController.hpp
#pragma once
#include "models/Game.hpp"
#include "views/components/mapView.hpp"
#include "views/components/screenScaler.hpp"

// The map cursor (MAP coordinates). Keyboard movement is screen-relative so
// it stays intuitive when the view is rotated; the mouse moves it too.
class CursorController {
public:
    int  gx() const { return gx_; }
    int  gy() const { return gy_; }
    bool active() const { return gx_ >= 0 && gy_ >= 0; }

    void reset()            { gx_ = -1; gy_ = -1; }
    void set(int gx, int gy) { gx_ = gx; gy_ = gy; }

    // If the cursor is off-map, parks it on the first living player unit
    // (or the map centre).
    void ensureInBounds(const Game& g);

    // One step in SCREEN space (dsx/dsy in -1..1).
    void move(const Game& g, const mapView& mv, int dsx, int dsy);

    // Tile under the mouse; false if the mouse is off-map.
    bool mouseTile(const mapView& mv, const screenScaler& sc, int& gx, int& gy) const;

    // Follows the mouse only while it is actually moving, so keyboard
    // navigation isn't overwritten every frame by a resting mouse.
    void followMouse(const mapView& mv, const screenScaler& sc);

private:
    int gx_ = -1, gy_ = -1;
};
