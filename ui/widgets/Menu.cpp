//ui/widgets/Menu.cpp
#include "ui/widgets/Menu.hpp"
#include "ui/ScreenScaler.hpp"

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
