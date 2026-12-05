//controllers/deployController.cpp
#include "controllers/deployController.hpp"
#include "controllers/deployment.hpp"
#include "views/components/setupView.hpp"
#include "raylib.h"
#include <utility>

void DeployController::activate(Game& g, int gx, int gy) {
    if (!g.map().inBounds(gx, gy)) return;

    UnitOwnInfantryLine* at = nullptr;
    for (auto& u : g.ownInfantry())
        if (u.isAlive() && u.gridX == gx && u.gridY == gy) { at = &u; break; }

    if (heldUnitId_ == -1) {
        if (at) heldUnitId_ = at->id;
        return;
    }

    UnitOwnInfantryLine* held = g.ownById(heldUnitId_);
    if (!held) { heldUnitId_ = -1; return; }
    if (at == held) { heldUnitId_ = -1; return; }          // click again = drop

    ZoneRect zone = deployment::playerZone(terrain_);
    if (!zone.contains(gx, gy)) return;                    // only start points

    if (at) {
        std::swap(at->gridX, held->gridX);
        std::swap(at->gridY, held->gridY);
    } else if (!g.tileOccupied(gx, gy)) {
        held->gridX = gx; held->gridY = gy;
    } else {
        return;
    }
    heldUnitId_ = -1;
}

DeployResult DeployController::update(BattleSession& s, const mapView& mv, const screenScaler& sc) {
    const KeyBindings& keys = settings_.keys();
    Game& g = s.game;

    cursor_.followMouse(mv, sc);

    if (keys.pressed(Action::MoveLeft))  cursor_.move(g, mv, -1,  0);
    if (keys.pressed(Action::MoveRight)) cursor_.move(g, mv,  1,  0);
    if (keys.pressed(Action::MoveUp))    cursor_.move(g, mv,  0, -1);
    if (keys.pressed(Action::MoveDown))  cursor_.move(g, mv,  0,  1);

    if (keys.pressed(Action::Confirm))
        activate(g, cursor_.gx(), cursor_.gy());

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        Vector2 v = realToVirtual(GetMousePosition(), sc.baseWidth(), sc.baseHeight());
        if (CheckCollisionPointRec(v, setupView::beginButtonRect())) return DeployResult::BeginBattle;
        if (CheckCollisionPointRec(v, setupView::backButtonRect()))  return DeployResult::BackToSetup;
        int gx, gy;
        if (cursor_.mouseTile(mv, sc, gx, gy)) { cursor_.set(gx, gy); activate(g, gx, gy); }
    }

    if (keys.pressed(Action::EndTurn)) return DeployResult::BeginBattle;
    settings_.handleViewHotkeys();
    if (IsKeyPressed(KEY_ESCAPE)) return DeployResult::OpenSettings;
    return DeployResult::None;
}
