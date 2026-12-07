//app/scenes/BattleScene.cpp
#include "app/scenes/BattleScene.hpp"
#include "app/AppContext.hpp"
#include "app/SceneStack.hpp"
#include "app/scenes/GameOverScene.hpp"
#include "app/scenes/SettingsScene.hpp"
#include <memory>
#include <utility>

BattleScene::BattleScene(std::shared_ptr<Battle> battle, Cursor cursor)
    : battle_(std::move(battle)), cursor_(cursor) {
    cursor_.ensureInBounds(*battle_);
}

// ---- selection ----

void BattleScene::select(int unitId) {
    selectedId_ = unitId;
    refreshReach();
}

void BattleScene::deselect() {
    selectedId_ = -1;
    reach_.clear();
}

void BattleScene::refreshReach() {
    reach_.clear();
    const Unit* u = battle_->unit(selectedId_);
    if (u && u->isAlive() && !u->hasMoved && !u->hasActed &&
        battle_->phase() == Phase::PlayerTurn)
        reach_ = battle_->reachable(*u);
}

// Advances selection to the next player unit that has not acted, in scan
// order, wrapping around. No-op if no such unit exists.
void BattleScene::selectNextReady() {
    if (battle_->phase() != Phase::PlayerTurn) return;

    std::vector<int> ready;
    for (const auto& u : battle_->units())
        if (u.side == Side::Player && u.isAlive() && !u.hasActed) ready.push_back(u.id);
    if (ready.empty()) { deselect(); return; }

    int currentPos = -1;
    for (size_t i = 0; i < ready.size(); ++i)
        if (ready[i] == selectedId_) { currentPos = (int)i; break; }

    select(ready[(currentPos + 1) % (int)ready.size()]);
}

// ---- commands ----

void BattleScene::activateTile(int gx, int gy) {
    if (battle_->phase() != Phase::PlayerTurn) return;
    if (!battle_->map().inBounds(gx, gy)) return;

    const Unit* here = battle_->unitAt(gx, gy);

    if (selectedId_ == -1) {
        if (here && here->side == Side::Player && !here->hasActed) select(here->id);
        return;
    }

    const Unit* sel = battle_->unit(selectedId_);
    if (!sel || !sel->isAlive()) { deselect(); return; }

    if (here && here->side == Side::Enemy) {
        // Out of range / already acted: refused, selection stays.
        if (battle_->attack(selectedId_, here->id)) deselect();
        return;
    }

    if (here && here->side == Side::Player) {
        if (!here->hasActed) select(here->id);
        return;
    }

    if (battle_->move(selectedId_, gx, gy)) {
        // Moved with nothing to shoot at: the Battle already ended its turn.
        const Unit* u = battle_->unit(selectedId_);
        if (!u || u->hasActed) deselect();
        else refreshReach();
    }
}

void BattleScene::endTurn() {
    if (battle_->phase() != Phase::PlayerTurn) return;
    battle_->endTurn();    // events are ignored for now (hook for animation)
    deselect();
}

// ---- frame ----

void BattleScene::update(AppContext& ctx, const std::vector<Intent>& intents) {
    for (const Intent& in : intents) {
        switch (in.type) {
            case IntentType::PointerMoved:
                cursor_.trackPointer(ctx.viewport, in.px, in.py);
                break;
            case IntentType::CursorMove:
                cursor_.move(ctx.viewport, *battle_, in.dx, in.dy);
                break;
            case IntentType::Confirm:
                if (cursor_.valid()) activateTile(cursor_.gx, cursor_.gy);
                break;
            case IntentType::EndTurn:    endTurn(); break;
            case IntentType::NextUnit:   selectNextReady(); break;
            case IntentType::RotateView: ctx.rotateView(1); break;
            case IntentType::Fullscreen: ctx.toggleFullscreen(); break;
            case IntentType::MenuBack:   // fixed: never rebindable
                ctx.scenes->push(std::make_unique<SettingsScene>(
                    "End Turn",
                    [this](AppContext&) { endTurn(); }));
                break;

            case IntentType::PointerClicked: {
                int gx, gy;
                if (ctx.viewport.tileFromPoint(in.px, in.py, gx, gy)) {
                    cursor_.gx = gx; cursor_.gy = gy;   // a click re-syncs the cursor
                    activateTile(gx, gy);
                }
                break;
            }
            default: break;
        }
    }

    if (battle_->isOver()) ctx.scenes->replace(std::make_unique<GameOverScene>());
}

void BattleScene::draw(AppContext& ctx, bool onTop) {
    maps_.draw(battle_->map(), ctx.viewport, cursor_.gx, cursor_.gy);
    units_.draw(*battle_, ctx.viewport, selectedId_, reach_);
    hud_.draw(*battle_, selectedId_);
    if (onTop && cursor_.valid())
        hud_.drawHoverPreview(*battle_, selectedId_, reach_, cursor_.gx, cursor_.gy);
}
