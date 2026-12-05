//views/components/unitView.cpp
#include "views/components/unitView.hpp"
#include <cmath>
#include <cstdlib>

static void drawNATOInfantry(float cx, float cy, float s, Color fill, Color line) {
    float half = s * 0.5f;
    Rectangle r = { cx - half, cy - half, s, s };
    DrawRectangleRec(r, fill);
    DrawRectangleLinesEx(r, 2.0f, line);
    DrawLineEx({r.x, r.y},           {r.x + r.width, r.y + r.height}, 2.0f, line);
    DrawLineEx({r.x + r.width, r.y}, {r.x, r.y + r.height},           2.0f, line);
}

void unitView::draw(const BattleSession& s, const mapView& mv) const {
    const Game& g = s.game;
    const int selectedId = s.selection.selectedId();
    const int ts = mv.tileSize();

    // Currently selected unit (if any, and still alive).
    const UnitOwnInfantryLine* sel = nullptr;
    if (selectedId != -1)
        for (const auto& u : g.ownInfantry())
            if (u.id == selectedId && u.isAlive()) { sel = &u; break; }

    // Enemies the selected unit could attack right now (Manhattan range,
    // same rule as PlayerActionController::tryAttack).
    auto attackable = [&](const UnitEnemyInfantryLine& e) {
        if (!sel || sel->hasActed || !e.isAlive()) return false;
        int d = std::abs(e.gridX - sel->gridX) + std::abs(e.gridY - sel->gridY);
        return d <= sel->attackRange;
    };

    // Move-range highlight: sourced from the MovementController's Dijkstra,
    // so it matches what tryMove() actually allows.
    if (sel && !sel->hasMoved) {
        for (auto& p : s.movement.reachableTiles(sel->gridX, sel->gridY, sel->moveRange)) {
            const Tile& t = g.map().tileAt(p.first, p.second);
            // Tint the highlight by tile cost: cheap = blue, costly = warm.
            Color c = Fade(t.moveCost <= 1 ? SKYBLUE :
                           t.moveCost == 2 ? ORANGE  : DARKPURPLE, 0.35f);
            Rectangle r = mv.tileRect(p.first, p.second);
            DrawRectangleRec(r, c);
        }
    }

    // Attackable-enemy tint (under the unit symbols).
    for (const auto& e : g.enemyInfantry())
        if (attackable(e))
            DrawRectangleRec(mv.tileRect(e.gridX, e.gridY), Fade(RED, 0.40f));

    const float symSize = ts * 0.7f;
    const float pulse = 0.5f + 0.5f * std::sin((float)GetTime() * 6.0f);

    for (const auto& u : g.ownInfantry()) {
        if (!u.isAlive()) continue;
        Rectangle r = mv.tileRect(u.gridX, u.gridY);
        int px = (int)r.x, py = (int)r.y;
        // Turn state: ended (acted) = greyed out + check badge,
        //             moved but can still act = orange pip, ready = normal.
        const bool done = u.hasActed;
        if (done) DrawRectangleRec(r, Fade(BLACK, 0.30f));
        drawNATOInfantry(px + ts/2, py + ts/2, symSize,
                         done ? Color{ 95, 95, 105, 235 } : Fade(BLUE, 0.85f),
                         done ? Color{ 170, 170, 175, 255 } : RAYWHITE);
        if (u.id == selectedId)
            DrawRectangleLinesEx(r, 3.0f, YELLOW);
        float f = (float)u.hp / u.maxHp;
        DrawRectangle(px + 4, py + ts - 8, (int)((ts - 8) * f), 4, GREEN);

        const float bx = (float)(px + ts - 9), by = (float)(py + 9);
        if (done) {
            DrawCircle((int)bx, (int)by, 7.0f, Fade(BLACK, 0.75f));
            DrawLineEx({ bx - 4, by },     { bx - 1, by + 3 }, 2.0f, LIME);
            DrawLineEx({ bx - 1, by + 3 }, { bx + 4, by - 3 }, 2.0f, LIME);
        } else if (u.hasMoved) {
            DrawCircle((int)bx, (int)by, 5.0f, ORANGE);
        }
    }

    for (const auto& e : g.enemyInfantry()) {
        if (!e.isAlive()) continue;
        Rectangle r = mv.tileRect(e.gridX, e.gridY);
        int px = (int)r.x, py = (int)r.y;
        drawNATOInfantry(px + ts/2, py + ts/2, symSize,
                         Fade(RED, 0.85f), RAYWHITE);
        float f = (float)e.hp / e.maxHp;
        DrawRectangle(px + 4, py + ts - 8, (int)((ts - 8) * f), 4, ORANGE);

        // Pulsing red border marks enemies in the selected unit's range.
        if (attackable(e))
            DrawRectangleLinesEx(r, 3.0f, Fade({ 255, 40, 40, 255 }, 0.55f + 0.45f * pulse));
    }
}
