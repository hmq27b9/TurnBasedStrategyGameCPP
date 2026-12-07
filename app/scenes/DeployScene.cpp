//app/scenes/DeployScene.cpp
#include "app/scenes/DeployScene.hpp"
#include "app/AppContext.hpp"
#include "app/SceneStack.hpp"
#include "app/scenes/BattleScene.hpp"
#include "app/scenes/SetupScene.hpp"
#include "app/scenes/SettingsScene.hpp"
#include "raylib.h"
#include <memory>

DeployScene::DeployScene(AppContext& ctx) : battle_(ctx.battle) {
    cursor_.ensureInBounds(*battle_);
}

void DeployScene::activate(AppContext& ctx, int gx, int gy) {
    if (!battle_->map().inBounds(gx, gy)) return;

    const Unit* at = battle_->unitAt(gx, gy);
    if (at && at->side != Side::Player) at = nullptr;

    if (heldUnitId_ == -1) {
        if (at) heldUnitId_ = at->id;
        return;
    }

    const Unit* held = battle_->unit(heldUnitId_);
    if (!held) { heldUnitId_ = -1; return; }
    if (at == held) { heldUnitId_ = -1; return; }           // click again = drop

    if (!deployment::playerZone(ctx.terrain).contains(gx, gy)) return;   // only start points

    if (at) {
        battle_->swapPositions(at->id, held->id);
    } else if (!battle_->relocate(held->id, gx, gy)) {
        return;
    }
    heldUnitId_ = -1;
}

void DeployScene::beginBattle(AppContext& ctx) {
    heldUnitId_ = -1;
    ctx.scenes->replace(std::make_unique<BattleScene>(battle_, cursor_));
}

void DeployScene::backToSetup(AppContext& ctx) {
    heldUnitId_ = -1;
    ctx.scenes->replace(std::make_unique<SetupScene>());
}

void DeployScene::update(AppContext& ctx, const std::vector<Intent>& intents) {
    for (const Intent& in : intents) {
        switch (in.type) {
            case IntentType::PointerMoved:
                cursor_.trackPointer(ctx.viewport, in.px, in.py);
                break;
            case IntentType::CursorMove:
                cursor_.move(ctx.viewport, *battle_, in.dx, in.dy);
                break;
            case IntentType::Confirm:
                activate(ctx, cursor_.gx, cursor_.gy);
                break;

            case IntentType::PointerClicked: {
                const Vector2 v{ in.px, in.py };
                if (CheckCollisionPointRec(v, SetupRenderer::beginButtonRect())) { beginBattle(ctx); return; }
                if (CheckCollisionPointRec(v, SetupRenderer::backButtonRect()))  { backToSetup(ctx); return; }
                int gx, gy;
                if (ctx.viewport.tileFromPoint(in.px, in.py, gx, gy)) {
                    cursor_.gx = gx; cursor_.gy = gy;
                    activate(ctx, gx, gy);
                }
                break;
            }

            case IntentType::EndTurn:    beginBattle(ctx); return;
            case IntentType::RotateView: ctx.rotateView(1); break;
            case IntentType::Fullscreen: ctx.toggleFullscreen(); break;
            case IntentType::MenuBack:
                ctx.scenes->push(std::make_unique<SettingsScene>(
                    "Back to Setup",
                    [this](AppContext& c) { backToSetup(c); }));
                break;
            default: break;
        }
    }
}

void DeployScene::draw(AppContext& ctx, bool onTop) {
    const Battle& b = *battle_;

    maps_.draw(b.map(), ctx.viewport, cursor_.gx, cursor_.gy);
    setup_.drawZones(ctx.viewport, deployment::playerZone(ctx.terrain),
                                   deployment::enemyZone(ctx.terrain));
    units_.draw(b, ctx.viewport, -1, {});
    setup_.drawHeld(b, ctx.viewport, heldUnitId_);

    const Vector2 v = ctx.pointer();
    const bool beginHov = onTop && CheckCollisionPointRec(v, SetupRenderer::beginButtonRect());
    const bool backHov  = onTop && CheckCollisionPointRec(v, SetupRenderer::backButtonRect());

    DeployHints hints;
    hints.select  = KeyBindings::keyName(ctx.keys.get(Action::Confirm, 0));
    hints.endTurn = KeyBindings::keyName(ctx.keys.get(Action::EndTurn, 0));
    hints.rotate  = KeyBindings::keyName(ctx.keys.get(Action::RotateView, 0));

    setup_.drawDeployPanel(b, heldUnitId_, ctx.settings.viewRotation, hints,
                           deployment::startPoints(ctx.terrain), beginHov, backHov);
}
