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

void unitView::draw(const Game& g, const mapView& mv,
                    const generalController& ctrl) const {
    int ts = mv.tileSize(), ox = mv.originX(), oy = mv.originY();

    // Currently selected unit (if any, and still able to act).
    const UnitOwnInfantryLine* sel = nullptr;
    if (g.selectedUnitId != -1)
        for (const auto& u : g.ownInfantry())
            if (u.id == g.selectedUnitId && u.isAlive()) { sel = &u; break; }

    // Enemies the selected unit could attack right now (Manhattan range,
    // same rule as generalController::tryAttack).
    auto attackable = [&](const UnitEnemyInfantryLine& e) {
        if (!sel || sel->hasActed || !e.isAlive()) return false;
        int d = std::abs(e.gridX - sel->gridX) + std::abs(e.gridY - sel->gridY);
        return d <= sel->attackRange;
    };

    // Move-range highlight — sourced from the controller's Dijkstra, so it
    // matches what tryMove() actually allows.
    if (sel && !sel->hasMoved) {
        for (auto& p : ctrl.reachableTiles(sel->gridX, sel->gridY, sel->moveRange)) {
            int gx = p.first, gy = p.second;
            const Tile& t = g.map().tileAt(gx, gy);
            // Tint the highlight by tile cost: cheap = blue, costly = warm.
            Color c = Fade(t.moveCost <= 1 ? SKYBLUE :
                           t.moveCost == 2 ? ORANGE  : DARKPURPLE, 0.35f);
            DrawRectangle(ox + gx*ts, oy + gy*ts, ts, ts, c);
        }
    }

    // Attackable-enemy tint (under the unit symbols).
    for (const auto& e : g.enemyInfantry())
        if (attackable(e))
            DrawRectangle(ox + e.gridX*ts, oy + e.gridY*ts, ts, ts, Fade(RED, 0.40f));

    const float symSize = ts * 0.7f;
    const float pulse = 0.5f + 0.5f * std::sin((float)GetTime() * 6.0f);

    for (const auto& u : g.ownInfantry()) {
        if (!u.isAlive()) continue;
        int px = ox + u.gridX * ts, py = oy + u.gridY * ts;
        drawNATOInfantry(px + ts/2, py + ts/2, symSize,
                         Fade(BLUE, 0.85f), RAYWHITE);
        if (u.id == g.selectedUnitId)
            DrawRectangleLinesEx({ (float)px, (float)py, (float)ts, (float)ts }, 3.0f, YELLOW);
        float f = (float)u.hp / u.maxHp;
        DrawRectangle(px + 4, py + ts - 8, (int)((ts - 8) * f), 4, GREEN);
    }

    for (const auto& e : g.enemyInfantry()) {
        if (!e.isAlive()) continue;
        int px = ox + e.gridX * ts, py = oy + e.gridY * ts;
        drawNATOInfantry(px + ts/2, py + ts/2, symSize,
                         Fade(RED, 0.85f), RAYWHITE);
        float f = (float)e.hp / e.maxHp;
        DrawRectangle(px + 4, py + ts - 8, (int)((ts - 8) * f), 4, ORANGE);

        // Pulsing red border marks enemies in the selected unit's range.
        if (attackable(e)) {
            DrawRectangleLinesEx({ (float)px, (float)py, (float)ts, (float)ts },
                                 3.0f, Fade({ 255, 40, 40, 255 }, 0.55f + 0.45f * pulse));
        }
    }
}
