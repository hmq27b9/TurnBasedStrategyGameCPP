//controllers/battleInputController.cpp
#include "controllers/battleInputController.hpp"
#include "raylib.h"

BattleInputResult BattleInputController::update(BattleSession& s) {
    const KeyBindings& keys = settings_.keys();
    cursor_.followMouse(mapView_, scaler_);

    if (keys.pressed(Action::MoveLeft))  cursor_.move(s.game, mapView_, -1,  0);
    if (keys.pressed(Action::MoveRight)) cursor_.move(s.game, mapView_,  1,  0);
    if (keys.pressed(Action::MoveUp))    cursor_.move(s.game, mapView_,  0, -1);
    if (keys.pressed(Action::MoveDown))  cursor_.move(s.game, mapView_,  0,  1);

    if (keys.pressed(Action::Confirm) && cursor_.active())
        s.player.activateTile(cursor_.gx(), cursor_.gy());
    if (keys.pressed(Action::EndTurn))  s.turn.endTurn();
    if (keys.pressed(Action::NextUnit)) s.player.selectNextReady();
    settings_.handleViewHotkeys();

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        int gx, gy;
        if (cursor_.mouseTile(mapView_, scaler_, gx, gy)) {
            cursor_.set(gx, gy);   // a click re-syncs the cursor
            s.player.activateTile(gx, gy);
        }
    }

    // ESC is fixed: never rebindable.
    return IsKeyPressed(KEY_ESCAPE) ? BattleInputResult::OpenSettings
                                    : BattleInputResult::None;
}
