//controllers/cursorController.cpp
#include "controllers/cursorController.hpp"
#include "raylib.h"

void CursorController::ensureInBounds(const Game& g) {
    const Map& m = g.map();
    if (m.inBounds(gx_, gy_)) return;
    for (const auto& u : g.ownInfantry())
        if (u.isAlive()) { gx_ = u.gridX; gy_ = u.gridY; return; }
    gx_ = m.width()  / 2;
    gy_ = m.height() / 2;
}

void CursorController::move(const Game& g, const mapView& mv, int dsx, int dsy) {
    if (!g.map().inBounds(gx_, gy_)) { ensureInBounds(g); return; }
    int gx = gx_, gy = gy_;
    if (mv.stepOnScreen(gx, gy, dsx, dsy)) { gx_ = gx; gy_ = gy; }
}

bool CursorController::mouseTile(const mapView& mv, const screenScaler& sc,
                                 int& gx, int& gy) const {
    Vector2 v = realToVirtual(GetMousePosition(), sc.baseWidth(), sc.baseHeight());
    return mv.tileFromPoint(v.x, v.y, gx, gy);
}

void CursorController::followMouse(const mapView& mv, const screenScaler& sc) {
    Vector2 md = GetMouseDelta();
    if (md.x == 0.0f && md.y == 0.0f) return;
    int gx, gy;
    if (mouseTile(mv, sc, gx, gy)) { gx_ = gx; gy_ = gy; }
}
