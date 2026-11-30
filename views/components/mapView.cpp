//views/components/mapView.cpp
#include "views/components/mapView.hpp"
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

void mapView::drawCursor(int gx, int gy) const {
    const int px = ox_ + gx * ts_;
    const int py = oy_ + gy * ts_;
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
            int px = ox_ + x * ts_, py = oy_ + y * ts_;
            DrawRectangle(px, py, ts_, ts_, terrainColor(m.tileAt(x, y).terrain));
            DrawRectangleLines(px, py, ts_, ts_, Fade(BLACK, 0.15f));
        }

    // 2) Cursor on top of terrain (under units, which draw next).
    if (hoverGx >= 0 && hoverGy >= 0 && m.inBounds(hoverGx, hoverGy))
        drawCursor(hoverGx, hoverGy);
}
