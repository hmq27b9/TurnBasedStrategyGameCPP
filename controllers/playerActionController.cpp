//controllers/playerActionController.cpp
#include "controllers/playerActionController.hpp"

void PlayerActionController::selectNextReady() {
    if (!turn_.isPlayerTurn()) return;
    selection_.selectNextReady();
}

void PlayerActionController::activateTile(int gx, int gy) {
    if (!turn_.isPlayerTurn()) return;
    if (!game_.map().inBounds(gx, gy)) return;

    if (!selection_.hasSelection()) {
        for (auto& u : game_.ownInfantry())
            if (u.isAlive() && u.gridX == gx && u.gridY == gy && !u.hasActed) {
                selection_.select(u.id); return;
            }
        return;
    }

    if (!selection_.selected()) { selection_.deselect(); return; }

    for (auto& e : game_.enemyInfantry())
        if (e.isAlive() && e.gridX == gx && e.gridY == gy) { tryAttack(gx, gy); return; }

    for (auto& u : game_.ownInfantry())
        if (u.isAlive() && u.gridX == gx && u.gridY == gy) {
            selection_.select(u.id); return;
        }

    tryMove(gx, gy);
}

void PlayerActionController::tryMove(int gx, int gy) {
    UnitOwnInfantryLine* sel = selection_.selected();
    if (!sel || sel->hasMoved) return;
    if (!movement_.isReachable(sel->gridX, sel->gridY, sel->moveRange, gx, gy)) return;
    sel->gridX = gx; sel->gridY = gy;
    sel->hasMoved = true;

    // Moved and nothing to shoot at: the unit has nothing left to do, so its
    // turn ends now (shows greyed out, and Tab skips it).
    if (!combat_.hasEnemyInRange(*sel)) {
        sel->hasActed = true;
        selection_.deselect();
    }
}

void PlayerActionController::tryAttack(int gx, int gy) {
    UnitOwnInfantryLine* sel = selection_.selected();
    if (!sel) return;
    UnitEnemyInfantryLine* target = nullptr;
    for (auto& e : game_.enemyInfantry())
        if (e.isAlive() && e.gridX == gx && e.gridY == gy) { target = &e; break; }
    if (!target) return;
    if (CombatController::distance(gx, gy, sel->gridX, sel->gridY) > sel->attackRange) return;

    combat_.exchange(*sel, *target);
    sel->hasActed = true;
    selection_.deselect();
}
