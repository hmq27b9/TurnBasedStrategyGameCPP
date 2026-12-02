//views/components/setupView.cpp
#include "views/components/setupView.hpp"
#include "views/components/screenScaler.hpp"
#include <cmath>
#include <string>

static constexpr int PX = 840;   // same column as the battle HUD

Rectangle setupView::beginButtonRect() { return { 860.0f, 610.0f, 260.0f, 52.0f }; }
Rectangle setupView::backButtonRect()  { return { 860.0f, 550.0f, 260.0f, 44.0f }; }

const char* setupView::rotationName(int q) {
    switch (((q % 4) + 4) % 4) {
        case 0: return "0 deg";
        case 1: return "90 deg";
        case 2: return "180 deg";
        default: return "270 deg";
    }
}

void setupView::drawZones(const Game&, const mapView& mv,
                          const ZoneRect& pz, const ZoneRect& ez) const {
    auto fillZone = [&](const ZoneRect& z, Color tint) {
        Rectangle r = mv.regionRect(z.x0, z.y0, z.x1, z.y1);
        DrawRectangleRec(r, Fade(tint, 0.22f));
        DrawRectangleLinesEx(r, 2.0f, Fade(tint, 0.9f));
    };
    fillZone(pz, SKYBLUE);
    fillZone(ez, RED);

    // Start points: a dot on every tile of the player's zone.
    for (int y = pz.y0; y <= pz.y1; ++y)
        for (int x = pz.x0; x <= pz.x1; ++x) {
            Rectangle t = mv.tileRect(x, y);
            DrawCircle((int)(t.x + t.width / 2), (int)(t.y + t.height / 2), 3.0f, Fade(WHITE, 0.55f));
        }
}

void setupView::drawHeld(const Game& g, const mapView& mv, int heldId) const {
    if (heldId == -1) return;
    for (const auto& u : g.ownInfantry()) {
        if (u.id != heldId || !u.isAlive()) continue;
        float pulse = 0.5f + 0.5f * std::sin((float)GetTime() * 7.0f);
        DrawRectangleLinesEx(mv.tileRect(u.gridX, u.gridY), 4.0f, Fade(YELLOW, 0.6f + 0.4f * pulse));
    }
}

void setupView::drawConfigPanel(const SetupConfig& cfg, int row,
                                int startPoints, int maxOwn, int maxEnemy) const {
    DrawTextHi("BATTLE SETUP", PX, 20, 24, GOLD);
    DrawTextHi("Choose the size of both forces", PX, 52, 14, LIGHTGRAY);

    int y = 100;
    auto drawRow = [&](int i, const char* label, const std::string& val, bool arrows) {
        bool sel = (row == i);
        if (sel) DrawRectangle(PX - 12, y - 6, 420, 34, Fade(YELLOW, 0.12f));
        DrawTextHi(label, PX, y, 18, sel ? YELLOW : RAYWHITE);
        if (!val.empty()) {
            std::string s = arrows ? "<  " + val + "  >" : val;
            DrawTextHi(s.c_str(), PX + 190, y, 18, sel ? YELLOW : LIGHTGRAY);
        }
        y += 44;
    };
    drawRow((int)SetupRow::OwnUnits,   "Your units",  std::to_string(cfg.ownCount),     true);
    drawRow((int)SetupRow::EnemyUnits, "Enemy units", std::to_string(cfg.enemyCount),   true);
    drawRow((int)SetupRow::Deploy,     "Deploy >",    "", false);
    drawRow((int)SetupRow::Quit,       "Quit Game",   "", false);

    y += 10;
    DrawTextHi(TextFormat("Start points: %d", startPoints), PX, y, 14, SKYBLUE); y += 22;
    DrawTextHi(TextFormat("Max units: you %d  /  enemy %d", maxOwn, maxEnemy), PX, y, 14, LIGHTGRAY); y += 22;
    DrawTextHi("Blue zone = you, red zone = enemy", PX, y, 14, DARKGRAY);

    DrawTextHi("UP/DOWN select   LEFT/RIGHT change", PX, 650, 13, DARKGRAY);
    DrawTextHi("ENTER confirm   ESC settings", PX, 668, 13, DARKGRAY);
}

static void drawBtn(Rectangle r, const char* label, bool hovered) {
    DrawRectangleRec(r, hovered ? Color{ 80, 140, 200, 255 } : Color{ 50, 60, 80, 255 });
    DrawRectangleLinesEx(r, 2.0f, hovered ? SKYBLUE : GOLD);
    int fs = 20, tw = MeasureText(label, fs);
    DrawTextHi(label, (int)(r.x + (r.width - tw) / 2), (int)(r.y + (r.height - fs) / 2), fs, RAYWHITE);
}

void setupView::drawDeployPanel(const Game& g, int heldId, int viewRotation,
                                const KeyBindings& keys, int startPoints,
                                bool beginHovered, bool backHovered) const {
    DrawTextHi("DEPLOYMENT", PX, 20, 24, GOLD);
    DrawTextHi(TextFormat("Start points: %d   Units: %d", startPoints, (int)g.ownInfantry().size()),
               PX, 56, 14, SKYBLUE);
    DrawTextHi(TextFormat("View angle: %s (change in Settings)", rotationName(viewRotation)), PX, 78, 14, LIGHTGRAY);

    const UnitOwnInfantryLine* held = nullptr;
    if (heldId != -1)
        for (const auto& u : g.ownInfantry()) if (u.id == heldId) held = &u;
    if (held)
        DrawTextHi(TextFormat("Holding: %s - pick a blue tile", held->name.c_str()),
                   PX, 112, 16, YELLOW);
    else
        DrawTextHi("Pick up a unit to move it", PX, 112, 16, LIGHTGRAY);

    std::string sel = KeyBindings::keyName(keys.get(Action::Confirm, 0));
    std::string end = KeyBindings::keyName(keys.get(Action::EndTurn, 0));
    std::string rot = KeyBindings::keyName(keys.get(Action::RotateView, 0));
    DrawTextHi(TextFormat("[%s] / click: pick up, then place or swap", sel.c_str()), PX, 160, 14, LIGHTGRAY);
    DrawTextHi(TextFormat("[%s]: rotate view", rot.c_str()),                        PX, 182, 14, LIGHTGRAY);
    DrawTextHi(TextFormat("[%s]: begin battle", end.c_str()),                       PX, 204, 14, LIGHTGRAY);
    DrawTextHi("[Esc]: settings",                                                   PX, 226, 14, LIGHTGRAY);

    drawBtn(backButtonRect(),  "BACK TO SETUP", backHovered);
    drawBtn(beginButtonRect(), "BEGIN BATTLE",  beginHovered);
}
