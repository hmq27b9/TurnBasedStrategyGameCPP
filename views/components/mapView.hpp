//views/components/mapView.hpp
#pragma once
#include "models/Game.hpp"
#include "raylib.h"

// Draws the map and owns ALL map<->screen coordinate maths, including the
// view rotation (0..3 = 0/90/180/270 degrees clockwise). Everything else
// (units, zones, mouse picking, cursor movement) must go through tilePos(),
// tileFromPoint() and stepOnScreen() so it stays correct when rotated.
class mapView {
public:
    mapView(int tileSize, int ox, int oy) : ts_(tileSize), ox_(ox), oy_(oy) {}

    // Tells the view the map size and the area (logical coords) it may use;
    // tile size is chosen to fit, and the map is centred in the area.
    void setMap(int mapW, int mapH, int areaX, int areaY, int areaW, int areaH);
    void setRotation(int quarterTurns);
    int  rotation() const { return rot_; }

    // hoverGx/hoverGy = -1 means "no hover"; a cursor outline is drawn only
    // when both are >= 0 and inside the map.
    void draw(const Game& g, int hoverGx = -1, int hoverGy = -1) const;

    int tileSize() const { return ts_; }
    int originX()  const { return ox_; }
    int originY()  const { return oy_; }

    Vector2   tilePos(int gx, int gy) const;                  // top-left pixel
    Rectangle tileRect(int gx, int gy) const;
    Rectangle regionRect(int x0, int y0, int x1, int y1) const;   // bounding rect on screen
    bool tileFromPoint(float px, float py, int& gx, int& gy) const; // false if off-map
    // Moves (gx,gy) one step in SCREEN space (dsx/dsy in -1..1). False if it
    // would leave the map.
    bool stepOnScreen(int& gx, int& gy, int dsx, int dsy) const;

private:
    Color terrainColor(Terrain) const;
    void  drawCursor(int gx, int gy) const;
    void  refit();
    void  toScreenCell(int gx, int gy, int& sx, int& sy) const;
    void  fromScreenCell(int sx, int sy, int& gx, int& gy) const;
    int   screenCols() const { return (rot_ & 1) ? mapH_ : mapW_; }
    int   screenRows() const { return (rot_ & 1) ? mapW_ : mapH_; }

    int ts_, ox_, oy_;
    int mapW_ = 0, mapH_ = 0, rot_ = 0;
    int ax_ = 0, ay_ = 0, aw_ = 0, ah_ = 0;
};
