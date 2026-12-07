//ui/Viewport.cpp
#include "ui/Viewport.hpp"
#include <algorithm>
#include <cmath>

void Viewport::setMap(int mapW, int mapH, int ax, int ay, int aw, int ah) {
    mapW_ = mapW; mapH_ = mapH;
    ax_ = ax; ay_ = ay; aw_ = aw; ah_ = ah;
    refit();
}

void Viewport::setRotation(int quarterTurns) {
    rot_ = ((quarterTurns % 4) + 4) % 4;
    refit();
}

void Viewport::refit() {
    int cols = screenCols(), rows = screenRows();
    if (cols <= 0 || rows <= 0) return;
    ts_ = std::clamp(std::min(aw_ / cols, ah_ / rows), 20, 64);
    ox_ = ax_ + (aw_ - ts_ * cols) / 2;
    oy_ = ay_ + (ah_ - ts_ * rows) / 2;
}

// map tile -> screen cell (clockwise rotation: map bottom goes to screen left at 90)
void Viewport::toScreenCell(int x, int y, int& sx, int& sy) const {
    switch (rot_) {
        case 0:  sx = x;             sy = y;             break;
        case 1:  sx = mapH_ - 1 - y; sy = x;             break;
        case 2:  sx = mapW_ - 1 - x; sy = mapH_ - 1 - y; break;
        default: sx = y;             sy = mapW_ - 1 - x; break;
    }
}

void Viewport::fromScreenCell(int sx, int sy, int& x, int& y) const {
    switch (rot_) {
        case 0:  x = sx;             y = sy;             break;
        case 1:  x = sy;             y = mapH_ - 1 - sx; break;
        case 2:  x = mapW_ - 1 - sx; y = mapH_ - 1 - sy; break;
        default: x = mapW_ - 1 - sy; y = sx;             break;
    }
}

Vector2 Viewport::tilePos(int gx, int gy) const {
    int sx, sy;
    toScreenCell(gx, gy, sx, sy);
    return { (float)(ox_ + sx * ts_), (float)(oy_ + sy * ts_) };
}

Rectangle Viewport::tileRect(int gx, int gy) const {
    Vector2 p = tilePos(gx, gy);
    return { p.x, p.y, (float)ts_, (float)ts_ };
}

Rectangle Viewport::regionRect(int x0, int y0, int x1, int y1) const {
    int ax, ay, bx, by;
    toScreenCell(x0, y0, ax, ay);
    toScreenCell(x1, y1, bx, by);
    int minx = std::min(ax, bx), maxx = std::max(ax, bx);
    int miny = std::min(ay, by), maxy = std::max(ay, by);
    return { (float)(ox_ + minx * ts_), (float)(oy_ + miny * ts_),
             (float)((maxx - minx + 1) * ts_), (float)((maxy - miny + 1) * ts_) };
}

bool Viewport::tileFromPoint(float px, float py, int& gx, int& gy) const {
    // floor, not truncate: negative offsets must not land on cell 0
    int sx = (int)std::floor((px - ox_) / ts_);
    int sy = (int)std::floor((py - oy_) / ts_);
    if (sx < 0 || sy < 0 || sx >= screenCols() || sy >= screenRows()) return false;
    fromScreenCell(sx, sy, gx, gy);
    return true;
}

bool Viewport::stepOnScreen(int& gx, int& gy, int dsx, int dsy) const {
    int sx, sy;
    toScreenCell(gx, gy, sx, sy);
    sx += dsx; sy += dsy;
    if (sx < 0 || sy < 0 || sx >= screenCols() || sy >= screenRows()) return false;
    fromScreenCell(sx, sy, gx, gy);
    return true;
}
