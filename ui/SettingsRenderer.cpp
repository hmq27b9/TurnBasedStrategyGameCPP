//ui/SettingsRenderer.cpp
#include "ui/SettingsRenderer.hpp"
#include "ui/ScreenScaler.hpp"
#include "ui/widgets/Panel.hpp"

static constexpr int PANEL_W = 520;
static constexpr int PANEL_H = 400;

void SettingsRenderer::drawMain(const Menu& m, int baseW, int baseH) const {
    PanelOrigin p = drawPanel(baseW, baseH, PANEL_W, PANEL_H, "SETTINGS");
    MenuStyle s;   // defaults are the main-menu layout
    m.draw(p.x, p.y + 80, PANEL_W, s);
}

void SettingsRenderer::drawResolution(const Menu& m, int baseW, int baseH) const {
    PanelOrigin p = drawPanel(baseW, baseH, PANEL_W, PANEL_H, "RESOLUTION");
    MenuStyle s;
    s.rowStep = 30; s.highlightH = 26; s.fontSize = 17;
    s.labelX = 40;  s.cellFontSize = 14; s.cellX = { 260 };
    m.draw(p.x, p.y + 80, PANEL_W, s);
}

void SettingsRenderer::drawControls(const Menu& m, int baseW, int baseH) const {
    const int W = 560, H = 460;
    PanelOrigin p = drawPanel(baseW, baseH, W, H, "CONTROLS");
    DrawTextHi("Primary",   p.x + 300, p.y + 56, 13, DARKGRAY);
    DrawTextHi("Secondary", p.x + 420, p.y + 56, 13, DARKGRAY);

    MenuStyle s;
    s.rowStep = 34; s.highlightH = 28; s.fontSize = 17;
    s.cellFontSize = 16; s.cellX = { 300, 420 }; s.boxCells = true;
    m.draw(p.x, p.y + 80, W, s);

    DrawTextHi("UP/DOWN row  LEFT/RIGHT slot  ENTER rebind  BACKSPACE clear  ESC back",
               p.x + 24, p.y + H - 28, 13, DARKGRAY);
}
