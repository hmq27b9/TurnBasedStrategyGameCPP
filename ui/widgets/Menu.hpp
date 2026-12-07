//ui/widgets/Menu.hpp
#pragma once
#include "raylib.h"
#include <string>
#include <vector>

// One row: a label, optional value cells, optional ">" chevron.
struct MenuItem {
    std::string label;
    std::vector<std::string> cells;   // value columns (see MenuStyle::cellX)
    Color valueColor = LIGHTGRAY;
    bool chevron = false;             // draws ">" at the right edge
    bool danger  = false;             // orange highlight instead of yellow
};

// Layout knobs. All offsets are relative to the (x, w) passed to Menu::draw.
struct MenuStyle {
    int rowStep       = 48;
    int highlightH    = 30;
    int highlightDy   = 4;     // highlight starts this far above the text
    int highlightInset = 12;   // highlight is x+inset .. x+w-inset
    int fontSize      = 18;
    int labelX        = 24;
    int cellFontSize  = 18;
    std::vector<int> cellX = { 260 };
    int chevronX      = -36;   // from the right edge (x + w)
    bool boxCells     = false; // outline the active cell of the selected row
};

// Highlighted-row list. Replaces the hand-rolled row drawing that
// configView / setupView each had. Selection state lives here; the owning
// scene fills `items` from its own data.
struct Menu {
    std::vector<MenuItem> items;
    int  selected   = 0;
    int  activeCell = 0;       // boxCells only
    bool capturing  = false;   // boxCells only: shows "press key"

    int  count() const { return (int)items.size(); }
    void move(int delta);      // wraps around
    int  height(const MenuStyle& s) const { return count() * s.rowStep; }
    void draw(int x, int y, int w, const MenuStyle& s) const;
};
