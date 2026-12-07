//ui/HudRenderer.cpp
#include "ui/HudRenderer.hpp"
#include "ui/ScreenScaler.hpp"
#include <algorithm>

static const char* terrainName(Terrain t) {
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

static const char* terrainBlurb(Terrain t) {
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

static int defBonus(int defenseMod) { return 100 - defenseMod; }

static constexpr int HUD_X = 840;

void HudRenderer::draw(const Battle& b, int selectedId) const {
    DrawTextHi(b.mapName().c_str(), HUD_X, 20, 22, GOLD);

    const char* phaseTxt =
        b.phase() == Phase::PlayerTurn ? "PLAYER TURN" :
        b.phase() == Phase::EnemyTurn  ? "ENEMY TURN"  : "BATTLE OVER";
    DrawTextHi(phaseTxt, HUD_X, 50, 22, RAYWHITE);
    DrawTextHi(TextFormat("Turn %d", b.turnNumber()), HUD_X, 78, 18, LIGHTGRAY);

    // How many of our units can still act this turn.
    int ready = 0, total = 0;
    for (const auto& u : b.units())
        if (u.side == Side::Player && u.isAlive()) { ++total; if (!u.hasActed) ++ready; }
    DrawTextHi(TextFormat("Ready: %d/%d", ready, total), HUD_X + 120, 80, 16,
               ready > 0 ? SKYBLUE : GREEN);
    DrawTextHi("grey + check = turn ended, orange dot = moved", HUD_X, 96, 12, DARKGRAY);

    if (selectedId != -1) {
        if (const Unit* u = b.unit(selectedId)) {
            const Tile& t = b.map().tileAt(u->x, u->y);
            DrawTextHi(u->name.c_str(), HUD_X, 110, 22, YELLOW);
            DrawTextHi(TextFormat("HP %d/%d", u->hp, u->maxHp),
                       HUD_X, 138, 18, RAYWHITE);
            DrawTextHi(TextFormat("ATK %d  RNG %d", u->attackPower, u->attackRange),
                       HUD_X, 160, 18, RAYWHITE);
            DrawTextHi(TextFormat("On %s", terrainName(t.terrain)),
                       HUD_X, 182, 16, LIGHTGRAY);
            DrawTextHi(TextFormat("  atk %+d%%  def %+d%%",
                                  t.attackMod - 100, defBonus(t.defenseMod)),
                       HUD_X, 200, 14, DARKGRAY);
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

    DrawTextHi("CURSOR TILE", HUD_X, y, 12, DARKGRAY); y += 16;
    DrawTextHi(TextFormat("%d,%d  %s", hx, hy, terrainName(t.terrain)),
               HUD_X, y, 18, RAYWHITE); y += 22;
    DrawTextHi(terrainBlurb(t.terrain), HUD_X, y, 13, SKYBLUE); y += 18;
    DrawTextHi(TextFormat("move %d  |  atk %+d%%  def %+d%%",
                          t.moveCost, t.attackMod - 100, defBonus(t.defenseMod)),
               HUD_X, y, 13, LIGHTGRAY); y += 20;

    if (!t.walkable) {
        DrawTextHi("(impassable)", HUD_X, y, 13, ORANGE); y += 18;
    }

    const Unit* here = b.unitAt(hx, hy);
    if (here && here->side == Side::Player) {
        DrawTextHi(TextFormat("Friendly: %s  HP %d/%d",
                              here->name.c_str(), here->hp, here->maxHp),
                   HUD_X, y, 14, SKYBLUE); y += 18;
    } else if (here) {
        DrawTextHi(TextFormat("Hostile: %s  HP %d/%d",
                              here->name.c_str(), here->hp, here->maxHp),
                   HUD_X, y, 14, RED); y += 18;
    } else {
        DrawTextHi("(empty)", HUD_X, y, 13, DARKGRAY); y += 18;
    }

    y += 6;

    if (selectedId == -1) return;
    const Unit* sel = b.unit(selectedId);
    if (!sel || !sel->isAlive()) return;

    DrawTextHi("ACTION", HUD_X, y, 12, DARKGRAY); y += 16;

    const Unit* target = (here && here->side == Side::Enemy) ? here : nullptr;
    if (target) {
        if (rules::manhattan(target->x, target->y, sel->x, sel->y) > sel->attackRange) {
            DrawTextHi("Target out of range", HUD_X, y, 15, DARKGRAY);
            return;
        }

        const rules::AttackPreview p = b.preview(*sel, *target);

        DrawTextHi(TextFormat("Attack %s", target->name.c_str()),
                   HUD_X, y, 16, ORANGE); y += 20;
        DrawTextHi(TextFormat("  Deal %d  (%d -> %d)",
                              p.dealt, target->hp, p.defenderHpAfter),
                   HUD_X, y, 14, ORANGE); y += 18;

        if (!p.defenderDies) {
            if (p.canCounter) {
                DrawTextHi(TextFormat("  Take %d  (%d -> %d)",
                                      p.counter, sel->hp, p.attackerHpAfter),
                           HUD_X, y, 14, PURPLE); y += 18;
            } else {
                DrawTextHi("  No counter (out of its range)",
                           HUD_X, y, 13, DARKGRAY); y += 16;
            }
        } else {
            DrawTextHi("  Target will be eliminated",
                       HUD_X, y, 13, GREEN); y += 16;
        }

        const Tile& atkT = b.map().tileAt(sel->x, sel->y);
        const Tile& defT = b.map().tileAt(target->x, target->y);
        DrawTextHi(TextFormat("Atk tile: %s (atk %+d%%)",
                              terrainName(atkT.terrain), atkT.attackMod - 100),
                   HUD_X, y, 13, DARKGRAY); y += 16;
        DrawTextHi(TextFormat("Def tile: %s (def %+d%%)",
                              terrainName(defT.terrain), defBonus(defT.defenseMod)),
                   HUD_X, y, 13, DARKGRAY); y += 16;
        return;
    }

    if (here && here->side == Side::Player) {
        DrawTextHi("Own unit (Act to reselect)", HUD_X, y, 14, YELLOW);
        return;
    }

    if (std::find(moveTiles.begin(), moveTiles.end(), TilePos{hx, hy}) != moveTiles.end()) {
        DrawTextHi(TextFormat("Move here (cost %d)", t.moveCost),
                   HUD_X, y, 15, SKYBLUE);
    } else {
        DrawTextHi("Not reachable", HUD_X, y, 14, DARKGRAY);
    }
}
