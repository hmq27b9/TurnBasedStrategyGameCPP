//ui/UnitRenderer.cpp
#include "ui/UnitRenderer.hpp"
#include <cmath>

static void drawNATOInfantry(float cx, float cy, float s, Color fill, Color line) {
    float half = s * 0.5f;
    Rectangle r = { cx - half, cy - half, s, s };
    DrawRectangleRec(r, fill);
    DrawRectangleLinesEx(r, 2.0f, line);
    DrawLineEx({r.x, r.y},           {r.x + r.width, r.y + r.height}, 2.0f, line);
    DrawLineEx({r.x + r.width, r.y}, {r.x, r.y + r.height},           2.0f, line);
}

void UnitRenderer::draw(const Battle& b, const Viewport& vp,
                        int selectedId, const std::vector<TilePos>& moveTiles) const {
    const int ts = vp.tileSize();

    // Currently selected unit (if any, and still alive).
    const Unit* sel = (selectedId != -1) ? b.unit(selectedId) : nullptr;
    if (sel && !sel->isAlive()) sel = nullptr;

    // Enemies the selected unit could attack right now (Manhattan range).
    auto attackable = [&](const Unit& e) {
        if (!sel || sel->hasActed || !e.isAlive() || e.side == sel->side) return false;
        return rules::manhattan(e.x, e.y, sel->x, sel->y) <= sel->attackRange;
    };

    // Move-range highlight. Tint by tile cost: cheap = blue, costly = warm.
    for (const auto& p : moveTiles) {
        const Tile& t = b.map().tileAt(p.first, p.second);
        Color c = Fade(t.moveCost <= 1 ? SKYBLUE :
                       t.moveCost == 2 ? ORANGE  : DARKPURPLE, 0.35f);
        DrawRectangleRec(vp.tileRect(p.first, p.second), c);
    }

    // Attackable-enemy tint (under the unit symbols).
    for (const auto& u : b.units())
        if (attackable(u))
            DrawRectangleRec(vp.tileRect(u.x, u.y), Fade(RED, 0.40f));

    const float symSize = ts * 0.7f;
    const float pulse = 0.5f + 0.5f * std::sin((float)GetTime() * 6.0f);

    for (const auto& u : b.units()) {
        if (!u.isAlive()) continue;
        Rectangle r = vp.tileRect(u.x, u.y);
        int px = (int)r.x, py = (int)r.y;
        const float f = (float)u.hp / u.maxHp;

        if (u.side == Side::Player) {
            // Turn state: ended (acted) = greyed out + check badge,
            //             moved but can still act = orange pip, ready = normal.
            const bool done = u.hasActed;
            if (done) DrawRectangleRec(r, Fade(BLACK, 0.30f));
            drawNATOInfantry(px + ts/2, py + ts/2, symSize,
                             done ? Color{ 95, 95, 105, 235 } : Fade(BLUE, 0.85f),
                             done ? Color{ 170, 170, 175, 255 } : RAYWHITE);
            if (u.id == selectedId)
                DrawRectangleLinesEx(r, 3.0f, YELLOW);
            DrawRectangle(px + 4, py + ts - 8, (int)((ts - 8) * f), 4, GREEN);

            const float bx = (float)(px + ts - 9), by = (float)(py + 9);
            if (done) {
                DrawCircle((int)bx, (int)by, 7.0f, Fade(BLACK, 0.75f));
                DrawLineEx({ bx - 4, by },     { bx - 1, by + 3 }, 2.0f, LIME);
                DrawLineEx({ bx - 1, by + 3 }, { bx + 4, by - 3 }, 2.0f, LIME);
            } else if (u.hasMoved) {
                DrawCircle((int)bx, (int)by, 5.0f, ORANGE);
            }
        } else {
            drawNATOInfantry(px + ts/2, py + ts/2, symSize,
                             Fade(RED, 0.85f), RAYWHITE);
            DrawRectangle(px + 4, py + ts - 8, (int)((ts - 8) * f), 4, ORANGE);

            // Pulsing red border marks enemies in the selected unit's range.
            if (attackable(u))
                DrawRectangleLinesEx(r, 3.0f, Fade({ 255, 40, 40, 255 }, 0.55f + 0.45f * pulse));
        }
    }
}
