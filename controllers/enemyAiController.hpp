//controllers/enemyAiController.hpp
#pragma once
#include "models/Game.hpp"
#include "controllers/movementController.hpp"
#include "controllers/combatController.hpp"

// Enemy behaviour: move toward the nearest player unit, then attack.
class EnemyAiController {
public:
    EnemyAiController(Game& g, MovementController& mv, CombatController& cb)
        : game_(g), movement_(mv), combat_(cb) {}

    void runTurn();

private:
    // Moves to the reachable tile (cost-aware, may pass through fellow enemies)
    // that gets closest to the nearest player unit; ties prefer better cover.
    void moveUnit(UnitEnemyInfantryLine& e);

    Game& game_;
    MovementController& movement_;
    CombatController&   combat_;
};
