//ui/SetupRenderer.cpp
#include "ui/SetupRenderer.hpp"
#include "ui/ScreenScaler.hpp"
#include "ui/widgets/Button.hpp"
#include <cmath>

static constexpr int PX = 840;   // same column as the battle HUD

Rectangle SetupRenderer::beginButtonRect() { return { 860.0f, 610.0f, 260.0f, 52.0f }; }
Rectangle SetupRenderer::backButtonRect()  { return { 860.0f, 550.0f, 260.0f, 44.0f }; }

const char* SetupRenderer::rotationName(int q) {
    switch (((q % 4) + 4) % 4) {
        case 0: return "0 deg";
        case 1: return "90 deg";
        case 2: return "180 deg";
        default: return "270 deg";
    }
}

void SetupRenderer::drawZones(const Viewport& vp,
                              const ZoneRect& pz, const ZoneRect& ez) const {
    auto fillZone = [&](const ZoneRect& z, Color tint) {
        Rectangle r = vp.regionRect(z.x0, z.y0, z.x1, z.y1);
        DrawRectangleRec(r, Fade(tint, 0.22f));
        DrawRectangleLinesEx(r, 2.0f, Fade(tint, 0.9f));
    };
    fillZone(pz, SKYBLUE);
    fillZone(ez, RED);

    // Start points: a dot on every tile of the player's zone.
    for (int y = pz.y0; y <= pz.y1; ++y)
        for (int x = pz.x0; x <= pz.x1; ++x) {
            Rectangle t = vp.tileRect(x, y);
            DrawCircle((int)(t.x + t.width / 2), (int)(t.y + t.height / 2), 3.0f, Fade(WHITE, 0.55f));
        }
}

void SetupRenderer::drawHeld(const Battle& b, const Viewport& vp, int heldId) const {
    if (heldId == -1) return;
    for (const auto& u : b.units()) {
        if (u.id != heldId || !u.isAlive()) continue;
        float pulse = 0.5f + 0.5f * std::sin((float)GetTime() * 7.0f);
        DrawRectangleLinesEx(vp.tileRect(u.x, u.y), 4.0f, Fade(YELLOW, 0.6f + 0.4f * pulse));
    }
}

static MenuStyle configStyle() {
    MenuStyle s;
    s.rowStep = 44; s.highlightH = 34; s.highlightDy = 6; s.highlightInset = 0;
    s.fontSize = 18; s.labelX = 12; s.cellFontSize = 18; s.cellX = { 202 };
    return s;
}

void SetupRenderer::drawConfigPanel(const Menu& menu, int startPoints,
                                    int maxOwn, int maxEnemy) const {
    DrawTextHi("BATTLE SETUP", PX, 20, 24, GOLD);
    DrawTextHi("Choose the size of both forces", PX, 52, 14, LIGHTGRAY);

    const MenuStyle s = configStyle();
    menu.draw(PX - 12, 100, 420, s);

    int y = 100 + menu.height(s) + 10;
    DrawTextHi(TextFormat("Start points: %d", startPoints), PX, y, 14, SKYBLUE); y += 22;
    DrawTextHi(TextFormat("Max units: you %d  /  enemy %d", maxOwn, maxEnemy), PX, y, 14, LIGHTGRAY); y += 22;
    DrawTextHi("Blue zone = you, red zone = enemy", PX, y, 14, DARKGRAY);

    DrawTextHi("UP/DOWN select   LEFT/RIGHT change", PX, 650, 13, DARKGRAY);
    DrawTextHi("ENTER confirm   ESC settings", PX, 668, 13, DARKGRAY);
}

void SetupRenderer::drawDeployPanel(const Battle& b, int heldId, int viewRotation,
                                    const DeployHints& hints, int startPoints,
                                    bool beginHovered, bool backHovered) const {
    DrawTextHi("DEPLOYMENT", PX, 20, 24, GOLD);
    DrawTextHi(TextFormat("Start points: %d   Units: %d", startPoints, b.countAlive(Side::Player)),
               PX, 56, 14, SKYBLUE);
    DrawTextHi(TextFormat("View angle: %s (change in Settings)", rotationName(viewRotation)), PX, 78, 14, LIGHTGRAY);

    const Unit* held = (heldId != -1) ? b.unit(heldId) : nullptr;
    if (held)
        DrawTextHi(TextFormat("Holding: %s - pick a blue tile", held->name.c_str()),
                   PX, 112, 16, YELLOW);
    else
        DrawTextHi("Pick up a unit to move it", PX, 112, 16, LIGHTGRAY);

    DrawTextHi(TextFormat("[%s] / click: pick up, then place or swap", hints.select.c_str()), PX, 160, 14, LIGHTGRAY);
    DrawTextHi(TextFormat("[%s]: rotate view", hints.rotate.c_str()),                        PX, 182, 14, LIGHTGRAY);
    DrawTextHi(TextFormat("[%s]: begin battle", hints.endTurn.c_str()),                      PX, 204, 14, LIGHTGRAY);
    DrawTextHi("[Esc]: settings",                                                            PX, 226, 14, LIGHTGRAY);

    drawButton(backButtonRect(),  "BACK TO SETUP", backHovered);
    drawButton(beginButtonRect(), "BEGIN BATTLE",  beginHovered);
}
