//views/components/gameOverView.cpp
#include "views/components/gameOverView.hpp"
#include "views/components/screenScaler.hpp"

static constexpr int   GOBTN_W          = 220;
static constexpr int   GOBTN_H          = 56;
static constexpr int   GOBTN_GAP        = 40;
static constexpr int   GOBTN_Y          = 460;
static constexpr float GOBTN_HOVER_GROW = 4.0f;

Rectangle gameOverView::buttonRect(int index) {
    int total = GOBTN_W * 2 + GOBTN_GAP;
    int startX = (1280 - total) / 2;
    int x = startX + index * (GOBTN_W + GOBTN_GAP);
    return Rectangle{ (float)x, (float)GOBTN_Y, (float)GOBTN_W, (float)GOBTN_H };
}

static void drawButton(Rectangle r, const char* label, bool hovered) {
    Color fill    = hovered ? Color{  80, 140, 200, 255 } : Color{ 50,  60,  80, 255 };
    Color outline = hovered ? SKYBLUE                    : GOLD;
    DrawRectangleRec(r, fill);
    DrawRectangleLinesEx(r, 2.0f, outline);

    int fs = 22;
    int tw = MeasureText(label, fs);
    int tx = (int)(r.x + (r.width  - tw) / 2);
    int ty = (int)(r.y + (r.height - fs) / 2);
    DrawTextHi(label, tx, ty, fs, RAYWHITE);
}

void gameOverView::draw(int hovered) const {
    DrawTextHi("GAME OVER", 430, 220, 60, RED);
    DrawTextHi("Press R for a new battle, ESC to quit, or click below",
               290, 320, 18, LIGHTGRAY);

    const char* labels[2] = { "NEW BATTLE", "QUIT" };
    for (int i = 0; i < 2; ++i) {
        Rectangle r = buttonRect(i);
        if (hovered == i) {
            r.x      -= GOBTN_HOVER_GROW;
            r.y      -= GOBTN_HOVER_GROW;
            r.width  += GOBTN_HOVER_GROW * 2;
            r.height += GOBTN_HOVER_GROW * 2;
        }
        drawButton(r, labels[i], hovered == i);
    }
}
