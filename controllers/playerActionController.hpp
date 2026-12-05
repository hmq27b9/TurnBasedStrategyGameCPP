//controllers/playerActionController.hpp
#pragma once
#include "models/Game.hpp"
#include "controllers/selectionController.hpp"
#include "controllers/movementController.hpp"
#include "controllers/combatController.hpp"
#include "controllers/turnController.hpp"

// What the player can do on a tile: select a unit, move it, or attack.
// Mouse clicks and keyboard activation both go through activateTile().
class PlayerActionController {
public:
    PlayerActionController(Game& g, SelectionController& sel, MovementController& mv,
                           CombatController& cb, const TurnController& turn)
        : game_(g), selection_(sel), movement_(mv), combat_(cb), turn_(turn) {}

    // Grid-space "click this tile".
    void activateTile(int gx, int gy);

    // Selects the next unit that has not acted (no-op outside the player turn).
    void selectNextReady();

private:
    void tryMove(int gx, int gy);
    void tryAttack(int gx, int gy);

    Game& game_;
    SelectionController& selection_;
    MovementController&  movement_;
    CombatController&    combat_;
    const TurnController& turn_;
};
