//views/components/mapView.cpp
#include "views/components/mapView.hpp"
#include <algorithm>
#include <cmath>

Color mapView::terrainColor(Terrain t) const {
    switch (t) {
        case Terrain::Plain:    return { 140, 190, 110, 255 };
        case Terrain::Road:     return { 200, 180, 130, 255 };
        case Terrain::Wood:     return {  45,  95,  55, 255 };
        case Terrain::Hill:     return { 150, 140, 100, 255 };
        case Terrain::Mountain: return { 110, 100,  95, 255 };
        case Terrain::Swamp:    return {  70,  90,  70, 255 };
        case Terrain::River:    return {  70, 130, 200, 255 };
    }
    return WHITE;
}

// ---- view geometry ----

void mapView::setMap(int mapW, int mapH, int ax, int ay, int aw, int ah) {
    mapW_ = mapW; mapH_ = mapH;
    ax_ = ax; ay_ = ay; aw_ = aw; ah_ = ah;
    refit();
}

void mapView::setRotation(int quarterTurns) {
    rot_ = ((quarterTurns % 4) + 4) % 4;
    refit();
}

void mapView::refit() {
    int cols = screenCols(), rows = screenRows();
    if (cols <= 0 || rows <= 0) return;
    ts_ = std::clamp(std::min(aw_ / cols, ah_ / rows), 20, 64);
    ox_ = ax_ + (aw_ - ts_ * cols) / 2;
    oy_ = ay_ + (ah_ - ts_ * rows) / 2;
}

// map tile -> screen cell (clockwise rotation: map bottom goes to screen left at 90)
void mapView::toScreenCell(int x, int y, int& sx, int& sy) const {
    switch (rot_) {
        case 0:  sx = x;             sy = y;             break;
        case 1:  sx = mapH_ - 1 - y; sy = x;             break;
        case 2:  sx = mapW_ - 1 - x; sy = mapH_ - 1 - y; break;
        default: sx = y;             sy = mapW_ - 1 - x; break;
    }
}

void mapView::fromScreenCell(int sx, int sy, int& x, int& y) const {
    switch (rot_) {
        case 0:  x = sx;             y = sy;             break;
        case 1:  x = sy;             y = mapH_ - 1 - sx; break;
        case 2:  x = mapW_ - 1 - sx; y = mapH_ - 1 - sy; break;
        default: x = mapW_ - 1 - sy; y = sx;             break;
    }
}

Vector2 mapView::tilePos(int gx, int gy) const {
    int sx, sy;
    toScreenCell(gx, gy, sx, sy);
    return { (float)(ox_ + sx * ts_), (float)(oy_ + sy * ts_) };
}

Rectangle mapView::tileRect(int gx, int gy) const {
    Vector2 p = tilePos(gx, gy);
    return { p.x, p.y, (float)ts_, (float)ts_ };
}

Rectangle mapView::regionRect(int x0, int y0, int x1, int y1) const {
    int ax, ay, bx, by;
    toScreenCell(x0, y0, ax, ay);
    toScreenCell(x1, y1, bx, by);
    int minx = std::min(ax, bx), maxx = std::max(ax, bx);
    int miny = std::min(ay, by), maxy = std::max(ay, by);
    return { (float)(ox_ + minx * ts_), (float)(oy_ + miny * ts_),
             (float)((maxx - minx + 1) * ts_), (float)((maxy - miny + 1) * ts_) };
}

bool mapView::tileFromPoint(float px, float py, int& gx, int& gy) const {
    // floor, not truncate: negative offsets must not land on cell 0
    int sx = (int)std::floor((px - ox_) / ts_);
    int sy = (int)std::floor((py - oy_) / ts_);
    if (sx < 0 || sy < 0 || sx >= screenCols() || sy >= screenRows()) return false;
    fromScreenCell(sx, sy, gx, gy);
    return true;
}

bool mapView::stepOnScreen(int& gx, int& gy, int dsx, int dsy) const {
    int sx, sy;
    toScreenCell(gx, gy, sx, sy);
    sx += dsx; sy += dsy;
    if (sx < 0 || sy < 0 || sx >= screenCols() || sy >= screenRows()) return false;
    fromScreenCell(sx, sy, gx, gy);
    return true;
}

// ---- drawing ----

void mapView::drawCursor(int gx, int gy) const {
    Vector2 p = tilePos(gx, gy);
    const int px = (int)p.x, py = (int)p.y;
    const float pulse = 0.5f + 0.5f * std::sin((float)GetTime() * 5.0f);

    // Soft pulsing fill so the tile reads even at a glance.
    DrawRectangle(px, py, ts_, ts_, Fade(WHITE, 0.10f + 0.14f * pulse));

    // Thick white border with a dark edge on both sides: stays visible on
    // light terrain (road/plain) and on dark terrain (wood/swamp).
    Rectangle outer = { (float)px, (float)py, (float)ts_, (float)ts_ };
    Rectangle inner = { (float)px + 1, (float)py + 1, (float)ts_ - 2, (float)ts_ - 2 };
    DrawRectangleLinesEx(outer, 5.0f, Fade(BLACK, 0.85f));
    DrawRectangleLinesEx(inner, 3.0f, RAYWHITE);

    // Corner brackets in a vivid colour for extra pop.
    const int L = ts_ / 4, T = 3;
    const Color c = { 0, 230, 255, 255 };
    DrawRectangle(px,           py,           L, T, c);  DrawRectangle(px,           py,           T, L, c);
    DrawRectangle(px + ts_ - L, py,           L, T, c);  DrawRectangle(px + ts_ - T, py,           T, L, c);
    DrawRectangle(px,           py + ts_ - T, L, T, c);  DrawRectangle(px,           py + ts_ - L, T, L, c);
    DrawRectangle(px + ts_ - L, py + ts_ - T, L, T, c);  DrawRectangle(px + ts_ - T, py + ts_ - L, T, L, c);
}

void mapView::draw(const Game& g, int hoverGx, int hoverGy) const {
    const Map& m = g.map();

    // 1) Terrain + tile borders.
    for (int y = 0; y < m.height(); ++y)
        for (int x = 0; x < m.width(); ++x) {
            Vector2 p = tilePos(x, y);
            int px = (int)p.x, py = (int)p.y;
            DrawRectangle(px, py, ts_, ts_, terrainColor(m.tileAt(x, y).terrain));
            DrawRectangleLines(px, py, ts_, ts_, Fade(BLACK, 0.15f));
        }

    // 2) Cursor on top of terrain (under units, which draw next).
    if (hoverGx >= 0 && hoverGy >= 0 && m.inBounds(hoverGx, hoverGy))
        drawCursor(hoverGx, hoverGy);
}
