//ui/MapRenderer.cpp
#include "ui/MapRenderer.hpp"
#include <cmath>

Color MapRenderer::terrainColor(Terrain t) const {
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

void MapRenderer::drawCursor(const Viewport& vp, int gx, int gy) const {
    Vector2 p = vp.tilePos(gx, gy);
    const int ts = vp.tileSize();
    const int px = (int)p.x, py = (int)p.y;
    const float pulse = 0.5f + 0.5f * std::sin((float)GetTime() * 5.0f);

    // Soft pulsing fill so the tile reads even at a glance.
    DrawRectangle(px, py, ts, ts, Fade(WHITE, 0.10f + 0.14f * pulse));

    // Thick white border with a dark edge on both sides: stays visible on
    // light terrain (road/plain) and on dark terrain (wood/swamp).
    Rectangle outer = { (float)px, (float)py, (float)ts, (float)ts };
    Rectangle inner = { (float)px + 1, (float)py + 1, (float)ts - 2, (float)ts - 2 };
    DrawRectangleLinesEx(outer, 5.0f, Fade(BLACK, 0.85f));
    DrawRectangleLinesEx(inner, 3.0f, RAYWHITE);

    // Corner brackets in a vivid colour for extra pop.
    const int L = ts / 4, T = 3;
    const Color c = { 0, 230, 255, 255 };
    DrawRectangle(px,          py,          L, T, c);  DrawRectangle(px,          py,          T, L, c);
    DrawRectangle(px + ts - L, py,          L, T, c);  DrawRectangle(px + ts - T, py,          T, L, c);
    DrawRectangle(px,          py + ts - T, L, T, c);  DrawRectangle(px,          py + ts - L, T, L, c);
    DrawRectangle(px + ts - L, py + ts - T, L, T, c);  DrawRectangle(px + ts - T, py + ts - L, T, L, c);
}

void MapRenderer::draw(const Map& m, const Viewport& vp, int cursorGx, int cursorGy) const {
    const int ts = vp.tileSize();

    // 1) Terrain + tile borders.
    for (int y = 0; y < m.height(); ++y)
        for (int x = 0; x < m.width(); ++x) {
            Vector2 p = vp.tilePos(x, y);
            int px = (int)p.x, py = (int)p.y;
            DrawRectangle(px, py, ts, ts, terrainColor(m.tileAt(x, y).terrain));
            DrawRectangleLines(px, py, ts, ts, Fade(BLACK, 0.15f));
        }

    // 2) Cursor on top of terrain (under units, which draw next).
    if (cursorGx >= 0 && cursorGy >= 0 && m.inBounds(cursorGx, cursorGy))
        drawCursor(vp, cursorGx, cursorGy);
}
