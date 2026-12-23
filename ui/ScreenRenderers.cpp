//ui/ScreenRenderers.cpp
#include "ui/ScreenRenderers.hpp"
#include <algorithm>
#include <cmath>

using theme::SIDEBAR_X;
using theme::terrainName;
using theme::atkBonus;
using theme::defBonus;

void HudRenderer::draw(const Battle& b, int selectedId) const {
    DrawTextHi(b.mapName().c_str(), SIDEBAR_X, 20, 22, GOLD);

    const char* phaseTxt =
        b.phase() == Phase::PlayerTurn ? "PLAYER TURN" :
        b.phase() == Phase::EnemyTurn  ? "ENEMY TURN"  : "BATTLE OVER";
    DrawTextHi(phaseTxt, SIDEBAR_X, 50, 22, RAYWHITE);
    DrawTextHi(TextFormat("Turn %d", b.turnNumber()), SIDEBAR_X, 78, 18, LIGHTGRAY);

    // How many of our units can still act this turn.
    int ready = 0, total = 0;
    for (const auto& u : b.units())
        if (u.side == Side::Player && u.isAlive()) { ++total; if (!u.hasActed) ++ready; }
    DrawTextHi(TextFormat("Ready: %d/%d", ready, total), SIDEBAR_X + 120, 80, 16,
               ready > 0 ? SKYBLUE : GREEN);
    DrawTextHi("grey + check = turn ended, orange dot = moved", SIDEBAR_X, 96, 12, DARKGRAY);

    if (selectedId != -1) {
        if (const Unit* u = b.unit(selectedId)) {
            const Tile& t = b.map().tileAt(u->x, u->y);
            DrawTextHi(u->name.c_str(), SIDEBAR_X, 110, 22, YELLOW);
            DrawTextHi(TextFormat("HP %d/%d", u->hp, u->maxHp),
                       SIDEBAR_X, 138, 18, RAYWHITE);
            DrawTextHi(TextFormat("ATK %d  RNG %d", u->attackPower, u->attackRange),
                       SIDEBAR_X, 160, 18, RAYWHITE);
            DrawTextHi(TextFormat("On %s", terrainName(t.terrain)),
                       SIDEBAR_X, 182, 16, LIGHTGRAY);
            DrawTextHi(TextFormat("  atk %+d%%  def %+d%%",
                                  atkBonus(t.attackMod), defBonus(t.defenseMod)),
                       SIDEBAR_X, 200, 14, DARKGRAY);
        }
    }
}

void HudRenderer::drawHoverPreview(const Battle& b, int selectedId,
                                   const std::vector<TilePos>& moveTiles,
                                   int hx, int hy) const {
    if (b.phase() != Phase::PlayerTurn) return;
    if (!b.map().inBounds(hx, hy)) return;

    const Tile& t = b.map().tileAt(hx, hy);
    int y = 240;

    DrawTextHi("CURSOR TILE", SIDEBAR_X, y, 12, DARKGRAY); y += 16;
    DrawTextHi(TextFormat("%d,%d  %s", hx, hy, terrainName(t.terrain)),
               SIDEBAR_X, y, 18, RAYWHITE); y += 22;
    DrawTextHi(theme::terrainBlurb(t.terrain), SIDEBAR_X, y, 13, SKYBLUE); y += 18;
    DrawTextHi(TextFormat("move %+d  |  atk %+d%%  def %+d%%",
                          theme::moveBonus(t.moveCost), atkBonus(t.attackMod), defBonus(t.defenseMod)),
               SIDEBAR_X, y, 13, LIGHTGRAY); y += 20;

    if (!t.walkable) {
        DrawTextHi("(impassable)", SIDEBAR_X, y, 13, ORANGE); y += 18;
    }

    const Unit* here = b.unitAt(hx, hy);
    if (here) {
        const bool friendly = here->side == Side::Player;
        DrawTextHi(TextFormat("%s: %s  HP %d/%d", friendly ? "Friendly" : "Hostile",
                              here->name.c_str(), here->hp, here->maxHp),
                   SIDEBAR_X, y, 14, friendly ? SKYBLUE : RED); y += 18;
    } else {
        DrawTextHi("(empty)", SIDEBAR_X, y, 13, DARKGRAY); y += 18;
    }

    y += 6;

    if (selectedId == -1) return;
    const Unit* sel = b.unit(selectedId);
    if (!sel || !sel->isAlive()) return;

    DrawTextHi("ACTION", SIDEBAR_X, y, 12, DARKGRAY); y += 16;

    const Unit* target = (here && here->side == Side::Enemy) ? here : nullptr;
    if (target) {
        if (rules::manhattan(target->x, target->y, sel->x, sel->y) > sel->attackRange) {
            DrawTextHi("Target out of range", SIDEBAR_X, y, 15, DARKGRAY);
            return;
        }

        const rules::AttackPreview p = b.preview(*sel, *target);

        DrawTextHi(TextFormat("Attack %s", target->name.c_str()),
                   SIDEBAR_X, y, 16, ORANGE); y += 20;
        DrawTextHi(TextFormat("  Deal %d  (%d -> %d)",
                              p.dealt, target->hp, p.defenderHpAfter),
                   SIDEBAR_X, y, 14, ORANGE); y += 18;

        if (!p.defenderDies) {
            if (p.canCounter) {
                DrawTextHi(TextFormat("  Take %d  (%d -> %d)",
                                      p.counter, sel->hp, p.attackerHpAfter),
                           SIDEBAR_X, y, 14, PURPLE); y += 18;
            } else {
                DrawTextHi("  No counter (out of its range)",
                           SIDEBAR_X, y, 13, DARKGRAY); y += 16;
            }
        } else {
            DrawTextHi("  Target will be eliminated",
                       SIDEBAR_X, y, 13, GREEN); y += 16;
        }

        const Tile& atkT = b.map().tileAt(sel->x, sel->y);
        const Tile& defT = b.map().tileAt(target->x, target->y);
        DrawTextHi(TextFormat("Atk tile: %s (atk %+d%%)",
                              terrainName(atkT.terrain), atkBonus(atkT.attackMod)),
                   SIDEBAR_X, y, 13, DARKGRAY); y += 16;
        DrawTextHi(TextFormat("Def tile: %s (def %+d%%)",
                              terrainName(defT.terrain), defBonus(defT.defenseMod)),
                   SIDEBAR_X, y, 13, DARKGRAY); y += 16;
        return;
    }

    if (here && here->side == Side::Player) {
        DrawTextHi("Own unit (Act to reselect)", SIDEBAR_X, y, 14, YELLOW);
        return;
    }

    if (std::find(moveTiles.begin(), moveTiles.end(), TilePos{hx, hy}) != moveTiles.end()) {
        DrawTextHi(TextFormat("Move here (move %+d)", theme::moveBonus(t.moveCost)),
                   SIDEBAR_X, y, 15, SKYBLUE);
    } else {
        DrawTextHi("Not reachable", SIDEBAR_X, y, 14, DARKGRAY);
    }
}

using theme::SIDEBAR_X;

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
    DrawTextHi("BATTLE SETUP", SIDEBAR_X, 20, 24, GOLD);
    DrawTextHi("Choose the size of both forces", SIDEBAR_X, 52, 14, LIGHTGRAY);

    const MenuStyle s = configStyle();
    menu.draw(SIDEBAR_X - 12, 100, 420, s);

    int y = 100 + menu.height(s) + 10;
    DrawTextHi(TextFormat("Start points: %d", startPoints), SIDEBAR_X, y, 14, SKYBLUE); y += 22;
    DrawTextHi(TextFormat("Max units: you %d  /  enemy %d", maxOwn, maxEnemy), SIDEBAR_X, y, 14, LIGHTGRAY); y += 22;
    DrawTextHi("Blue zone = you, red zone = enemy", SIDEBAR_X, y, 14, DARKGRAY);

    DrawTextHi("UP/DOWN select   LEFT/RIGHT change", SIDEBAR_X, 650, 13, DARKGRAY);
    DrawTextHi("ENTER confirm   ESC settings", SIDEBAR_X, 668, 13, DARKGRAY);
}

void SetupRenderer::drawDeployPanel(const Battle& b, int heldId, int viewRotation,
                                    const DeployHints& hints, int startPoints,
                                    bool beginHovered, bool backHovered) const {
    DrawTextHi("DEPLOYMENT", SIDEBAR_X, 20, 24, GOLD);
    DrawTextHi(TextFormat("Start points: %d   Units: %d", startPoints, b.countAlive(Side::Player)),
               SIDEBAR_X, 56, 14, SKYBLUE);
    DrawTextHi(TextFormat("View angle: %s (change in Settings)", rotationName(viewRotation)), SIDEBAR_X, 78, 14, LIGHTGRAY);

    const Unit* held = (heldId != -1) ? b.unit(heldId) : nullptr;
    if (held)
        DrawTextHi(TextFormat("Holding: %s - pick a blue tile", held->name.c_str()),
                   SIDEBAR_X, 112, 16, YELLOW);
    else
        DrawTextHi("Pick up a unit to move it", SIDEBAR_X, 112, 16, LIGHTGRAY);

    DrawTextHi(TextFormat("[%s] / click: pick up, then place or swap", hints.select.c_str()), SIDEBAR_X, 160, 14, LIGHTGRAY);
    DrawTextHi(TextFormat("[%s]: rotate view", hints.rotate.c_str()),                        SIDEBAR_X, 182, 14, LIGHTGRAY);
    DrawTextHi(TextFormat("[%s]: begin battle", hints.endTurn.c_str()),                      SIDEBAR_X, 204, 14, LIGHTGRAY);
    DrawTextHi("[Esc]: settings",                                                            SIDEBAR_X, 226, 14, LIGHTGRAY);

    drawButton(backButtonRect(),  "BACK TO SETUP", backHovered);
    drawButton(beginButtonRect(), "BEGIN BATTLE",  beginHovered);
}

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
