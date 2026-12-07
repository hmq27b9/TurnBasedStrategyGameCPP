//ui/widgets/Button.cpp
#include "ui/widgets/Button.hpp"
#include "ui/ScreenScaler.hpp"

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
