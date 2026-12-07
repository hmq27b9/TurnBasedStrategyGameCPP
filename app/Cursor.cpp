//app/Cursor.cpp
#include "app/Cursor.hpp"

void Cursor::ensureInBounds(const Battle& b) {
    if (b.map().inBounds(gx, gy)) return;
    for (const auto& u : b.units())
        if (u.side == Side::Player && u.isAlive()) { gx = u.x; gy = u.y; return; }
    gx = b.map().width()  / 2;
    gy = b.map().height() / 2;
}

void Cursor::move(const Viewport& vp, const Battle& b, int dsx, int dsy) {
    if (!b.map().inBounds(gx, gy)) { ensureInBounds(b); return; }
    int x = gx, y = gy;
    if (vp.stepOnScreen(x, y, dsx, dsy)) { gx = x; gy = y; }
}

bool Cursor::trackPointer(const Viewport& vp, float px, float py) {
    int x, y;
    if (!vp.tileFromPoint(px, py, x, y)) return false;
    gx = x; gy = y;
    return true;
}
