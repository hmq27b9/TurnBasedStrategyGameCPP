//ui/Display.cpp
#include "ui/Display.hpp"
#include "rlgl.h"
#include <algorithm>
#include <cmath>

// Where the logical frame lands in the window (scaled to fit, centred).
// Shared by presentation and mouse mapping so the two cannot drift apart.
namespace {
struct Letterbox { float scale; int dx, dy, dw, dh; };

Letterbox letterbox(int sw, int sh, int baseW, int baseH) {
    float scale = std::min((float)sw / baseW, (float)sh / baseH);
    int dw = (int)(baseW * scale);
    int dh = (int)(baseH * scale);
    return { scale, (sw - dw) / 2, (sh - dh) / 2, dw, dh };
}
}

ScreenScaler::ScreenScaler(int baseW, int baseH) : baseW_(baseW), baseH_(baseH) {
    target_ = LoadRenderTexture(baseW_ * SS, baseH_ * SS);
    SetTextureFilter(target_.texture, TEXTURE_FILTER_BILINEAR);
}

ScreenScaler::~ScreenScaler() {
    if (IsWindowReady()) UnloadRenderTexture(target_);
}

void ScreenScaler::beginVirtual() {
    BeginTextureMode(target_);
    ClearBackground({ 30, 30, 40, 255 });

    // Shapes (rectangles/lines) inherit this 2x modelview scale, so they
    // render at SS-times density without any call-site changes.
    rlPushMatrix();
    rlScalef((float)SS, (float)SS, 1.0f);
}

void ScreenScaler::endVirtual() {
    rlPopMatrix();
    EndTextureMode();

    BeginDrawing();
    ClearBackground(BLACK);

    const Letterbox lb = letterbox(GetScreenWidth(), GetScreenHeight(), baseW_, baseH_);
    Rectangle src = { 0, 0, (float)target_.texture.width, -(float)target_.texture.height };
    Rectangle dst = { (float)lb.dx, (float)lb.dy, (float)lb.dw, (float)lb.dh };
    DrawTexturePro(target_.texture, src, dst, { 0, 0 }, 0.0f, WHITE);

    EndDrawing();
}

void DrawTextHi(const char* text, int x, int y, int sz, Color c) {
    DrawTextHi(text, (float)x, (float)y, (float)sz, c);
}

void DrawTextHi(const char* text, float x, float y, float sz, Color c) {
    // Bypass the ambient rlScalef so we can rasterize glyphs at SS*size
    // (sharp) instead of blitting size-sized glyphs and stretching them
    // (blurry). Position is multiplied manually to stay in the same visual
    // spot the call site expects.
    rlPushMatrix();
    rlLoadIdentity();
    DrawText(text,
             (int)std::round(x * ScreenScaler::SS),
             (int)std::round(y * ScreenScaler::SS),
             (int)std::round(sz * ScreenScaler::SS), c);
    rlPopMatrix();
}

Vector2 realToVirtual(Vector2 realPos, int baseW, int baseH) {
    int sw = GetScreenWidth();
    int sh = GetScreenHeight();
    if (sw == 0 || sh == 0) return realPos;

    const Letterbox lb = letterbox(sw, sh, baseW, baseH);
    return { (realPos.x - lb.dx) / lb.scale, (realPos.y - lb.dy) / lb.scale };
}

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

namespace theme {

const char* terrainName(Terrain t) {
    switch (t) {
        case Terrain::Plain:    return "Plain";
        case Terrain::Road:     return "Road";
        case Terrain::Wood:     return "Wood";
        case Terrain::Hill:     return "Hill";
        case Terrain::Mountain: return "Mountain";
        case Terrain::Swamp:    return "Swamp";
        case Terrain::River:    return "River";
    }
    return "?";
}

const char* terrainBlurb(Terrain t) {
    switch (t) {
        case Terrain::Plain:    return "Open ground - no modifiers";
        case Terrain::Road:     return "Fast but exposed";
        case Terrain::Wood:     return "Defensive cover - hard to hit";
        case Terrain::Hill:     return "High ground - good attack, exposed";
        case Terrain::Mountain: return "Steep climb - worst move cost, strong cover";
        case Terrain::Swamp:    return "Slow going, hard to hit";
        case Terrain::River:    return "Ford - attack, defense, move cost debuff";
    }
    return "";
}

Color terrainColor(Terrain t) {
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

} // namespace theme

void drawButton(Rectangle r, const char* label, bool hovered, int fontSize) {
    Color fill    = hovered ? Color{  80, 140, 200, 255 } : Color{ 50,  60,  80, 255 };
    Color outline = hovered ? SKYBLUE                    : GOLD;
    DrawRectangleRec(r, fill);
    DrawRectangleLinesEx(r, 2.0f, outline);

    int tw = MeasureText(label, fontSize);
    int tx = (int)(r.x + (r.width  - tw) / 2);
    int ty = (int)(r.y + (r.height - fontSize) / 2);
    DrawTextHi(label, tx, ty, fontSize, RAYWHITE);
}

void Menu::move(int delta) {
    int n = count();
    if (n <= 0) return;
    selected = ((selected + delta) % n + n) % n;
}

void Menu::draw(int x, int y, int w, const MenuStyle& s) const {
    for (int i = 0; i < count(); ++i) {
        const MenuItem& it = items[i];
        const bool sel = (i == selected);
        const int  yy  = y + i * s.rowStep;

        if (sel)
            DrawRectangle(x + s.highlightInset, yy - s.highlightDy,
                          w - 2 * s.highlightInset, s.highlightH,
                          Fade(it.danger ? ORANGE : YELLOW, it.danger ? 0.15f : 0.12f));

        Color labelColor = it.danger ? (sel ? ORANGE : RAYWHITE)
                                     : (sel ? YELLOW : RAYWHITE);
        DrawTextHi(it.label.c_str(), x + s.labelX, yy, s.fontSize, labelColor);

        for (int c = 0; c < (int)it.cells.size() && c < (int)s.cellX.size(); ++c) {
            const int cx = x + s.cellX[c];
            const bool cell = s.boxCells && sel && c == activeCell;
            if (cell)
                DrawRectangleLines(cx - 6, yy - 3, 104, 26, capturing ? ORANGE : YELLOW);

            const std::string& txt = (cell && capturing) ? std::string("press key") : it.cells[c];
            if (txt.empty()) continue;
            DrawTextHi(txt.c_str(), cx, yy, s.cellFontSize,
                       (cell && capturing) ? ORANGE : it.valueColor);
        }

        if (it.chevron)
            DrawTextHi(">", x + w + s.chevronX, yy, s.fontSize, sel ? YELLOW : DARKGRAY);
    }
}

PanelOrigin drawPanel(int baseW, int baseH, int w, int h, const char* title) {
    DrawRectangle(0, 0, baseW, baseH, Fade(BLACK, 0.65f));
    int px = (baseW - w) / 2;
    int py = (baseH - h) / 2;
    DrawRectangle(px, py, w, h, { 30, 30, 40, 255 });
    DrawRectangleLines(px, py, w, h, GOLD);
    DrawTextHi(title, px + 24, py + 20, 26, GOLD);
    return { px, py };
}
