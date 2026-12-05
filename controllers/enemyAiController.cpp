//controllers/enemyAiController.cpp
#include "controllers/enemyAiController.hpp"
#include <algorithm>
#include <cstdlib>

void EnemyAiController::moveUnit(UnitEnemyInfantryLine& e) {
    const Map& m = game_.map();
    auto distToNearest = [&](int x, int y) {
        int best = 9999;
        for (const auto& p : game_.ownInfantry())
            if (p.isAlive())
                best = std::min(best, std::abs(p.gridX - x) + std::abs(p.gridY - y));
        return best;
    };

    int bestDist = distToNearest(e.gridX, e.gridY);
    if (bestDist >= 9999 || bestDist <= 1) return;   // nobody left / already adjacent

    int bestX = e.gridX, bestY = e.gridY;
    int bestDef = m.tileAt(e.gridX, e.gridY).defenseMod;

    for (const auto& p : movement_.reachableFor(false, e.gridX, e.gridY, e.moveRange)) {
        int d   = distToNearest(p.first, p.second);
        int def = m.tileAt(p.first, p.second).defenseMod;
        if (d < bestDist || (d == bestDist && def < bestDef)) {
            bestDist = d; bestDef = def;
            bestX = p.first; bestY = p.second;
        }
    }
    e.gridX = bestX; e.gridY = bestY;
}

void EnemyAiController::runTurn() {
    static const int dx[4] = {1, -1, 0, 0};
    static const int dy[4] = {0, 0, 1, -1};

    for (auto& e : game_.enemyInfantry()) {
        if (!e.isAlive()) continue;
        moveUnit(e);

        for (int i = 0; i < 4; ++i) {
            UnitOwnInfantryLine* victim = nullptr;
            for (auto& p : game_.ownInfantry())
                if (p.isAlive() &&
                    p.gridX == e.gridX + dx[i] &&
                    p.gridY == e.gridY + dy[i]) { victim = &p; break; }
            if (!victim) continue;
            combat_.exchange(e, *victim);
            break;
        }
    }
}
