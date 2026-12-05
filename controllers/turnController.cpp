//controllers/turnController.cpp
#include "controllers/turnController.hpp"

void TurnController::endTurn() {
    if (phase_ != Phase::PlayerTurn) return;
    for (auto& u : game_.ownInfantry())   { u.hasMoved = false; u.hasActed = false; }
    for (auto& e : game_.enemyInfantry()) { e.hasMoved = false; e.hasActed = false; }
    phase_ = Phase::EnemyTurn;
    enemyAi_.runTurn();
    selection_.deselect();
    phase_ = Phase::PlayerTurn;
    ++turnNumber_;
    if (game_.isGameOver()) phase_ = Phase::BattleOver;
}
