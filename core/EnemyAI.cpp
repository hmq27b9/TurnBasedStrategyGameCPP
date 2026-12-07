//core/EnemyAI.cpp
#include "core/EnemyAI.hpp"
#include "core/Battle.hpp"
#include <algorithm>
#include <cstdlib>
#include <vector>

namespace {

int distToNearestPlayer(const Battle& b, int x, int y) {
    int best = 9999;
    for (const auto& p : b.units())
        if (p.side == Side::Player && p.isAlive())
            best = std::min(best, std::abs(p.x - x) + std::abs(p.y - y));
    return best;
}

// Moves to the reachable tile (cost-aware, may pass through fellow enemies)
// that gets closest to the nearest player unit; ties prefer better cover.
void enemyMove(Battle& b, int id) {
    const Unit* e = b.unit(id);
    if (!e) return;

    int bestDist = distToNearestPlayer(b, e->x, e->y);
    if (bestDist >= 9999 || bestDist <= 1) return;   // nobody left / already adjacent

    int bestX = e->x, bestY = e->y;
    int bestDef = b.map().tileAt(e->x, e->y).defenseMod;

    for (const auto& p : b.reachable(*e)) {
        int d   = distToNearestPlayer(b, p.first, p.second);
        int def = b.map().tileAt(p.first, p.second).defenseMod;
        if (d < bestDist || (d == bestDist && def < bestDef)) {
            bestDist = d; bestDef = def;
            bestX = p.first; bestY = p.second;
        }
    }
    if (bestX != e->x || bestY != e->y) b.move(id, bestX, bestY);
}

void enemyAttack(Battle& b, int id) {
    static const int dx[4] = {1, -1, 0, 0};
    static const int dy[4] = {0, 0, 1, -1};
    const Unit* e = b.unit(id);
    if (!e) return;
    for (int i = 0; i < 4; ++i) {
        const Unit* victim = b.unitAt(e->x + dx[i], e->y + dy[i]);
        if (!victim || victim->side != Side::Player) continue;
        b.attack(id, victim->id);
        break;
    }
}

} // namespace

namespace ai {

void runEnemyTurn(Battle& b) {
    std::vector<int> ids;
    for (const auto& u : b.units())
        if (u.side == Side::Enemy) ids.push_back(u.id);

    for (int id : ids) {
        const Unit* e = b.unit(id);
        if (!e || !e->isAlive()) continue;
        enemyMove(b, id);
        enemyAttack(b, id);
    }
}

} // namespace ai
