//ui/widgets/Panel.cpp
#include "ui/widgets/Panel.hpp"
#include "ui/ScreenScaler.hpp"
#include "raylib.h"

PanelOrigin drawPanel(int baseW, int baseH, int w, int h, const char* title) {
    DrawRectangle(0, 0, baseW, baseH, Fade(BLACK, 0.65f));
    int px = (baseW - w) / 2;
    int py = (baseH - h) / 2;
    DrawRectangle(px, py, w, h, { 30, 30, 40, 255 });
    DrawRectangleLines(px, py, w, h, GOLD);
    DrawTextHi(title, px + 24, py + 20, 26, GOLD);
    return { px, py };
}
