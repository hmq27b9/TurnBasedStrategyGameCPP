//controllers/turnController.hpp
#pragma once
#include "models/Game.hpp"
#include "controllers/selectionController.hpp"
#include "controllers/enemyAiController.hpp"

enum class Phase { PlayerTurn, EnemyTurn, BattleOver };

// Turn flow: phase, turn counter, ending the player's turn and running the
// enemy's.
class TurnController {
public:
    TurnController(Game& g, SelectionController& sel, EnemyAiController& ai)
        : game_(g), selection_(sel), enemyAi_(ai) {}

    Phase phase() const { return phase_; }
    int   turnNumber() const { return turnNumber_; }
    bool  isPlayerTurn() const { return phase_ == Phase::PlayerTurn; }

    void endTurn();

private:
    Game& game_;
    SelectionController& selection_;
    EnemyAiController&   enemyAi_;
    Phase phase_      = Phase::PlayerTurn;
    int   turnNumber_ = 1;
};
