//controllers/battleSession.hpp
#pragma once
#include "models/Game.hpp"
#include "controllers/selectionController.hpp"
#include "controllers/movementController.hpp"
#include "controllers/combatController.hpp"
#include "controllers/enemyAiController.hpp"
#include "controllers/turnController.hpp"
#include "controllers/playerActionController.hpp"

// One battle = one Game (model) + the controllers that operate on it.
// Rebuilt from scratch whenever the setup changes or a new battle starts.
struct BattleSession {
    explicit BattleSession(const MapData& data)
        : game(data),
          selection(game),
          movement(game),
          combat(game),
          enemyAi(game, movement, combat),
          turn(game, selection, enemyAi),
          player(game, selection, movement, combat, turn) {}

    BattleSession(const BattleSession&)            = delete;
    BattleSession& operator=(const BattleSession&) = delete;

    // Declaration order = construction order (dependencies first).
    Game                   game;
    SelectionController    selection;
    MovementController     movement;
    CombatController       combat;
    EnemyAiController      enemyAi;
    TurnController         turn;
    PlayerActionController player;
};
