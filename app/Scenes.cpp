//app/Scenes.cpp
#include "app/Scenes.hpp"
#include "app/App.hpp"
#include <memory>
#include <string>
#include "raylib.h"
#include <utility>
#include "ui/Display.hpp"
#include <algorithm>

void SetupScene::buildMenu(const AppContext& ctx) {
    auto row = [&](int i, const char* label, const std::string& val, bool arrows) {
        MenuItem it;
        it.label = label;
        if (!val.empty()) it.cells.push_back(arrows ? "<  " + val + "  >" : val);
        it.valueColor = (menu_.selected == i) ? YELLOW : LIGHTGRAY;
        return it;
    };
    menu_.items = {
        row(OwnUnits,   "Your units",  std::to_string(ctx.setup.ownCount),   true),
        row(EnemyUnits, "Enemy units", std::to_string(ctx.setup.enemyCount), true),
        row(Deploy,     "Deploy >",    "", false),
        row(Quit,       "Quit Game",   "", false),
    };
}

void SetupScene::adjust(AppContext& ctx, int delta) {
    switch (menu_.selected) {
        case OwnUnits:   ctx.setup.ownCount   += delta; break;
        case EnemyUnits: ctx.setup.enemyCount += delta; break;
        default: return;
    }
    deployment::clampConfig(ctx.terrain, ctx.setup);
    ctx.rebuildBattle();
}

void SetupScene::update(AppContext& ctx, const std::vector<Intent>& intents) {
    buildMenu(ctx);

    for (const Intent& in : intents) {
        switch (in.type) {
            case IntentType::MenuUp:    menu_.move(-1); break;
            case IntentType::MenuDown:  menu_.move(+1); break;
            case IntentType::MenuLeft:  adjust(ctx, -1); break;
            case IntentType::MenuRight: adjust(ctx, +1); break;

            case IntentType::MenuConfirm:
                switch (menu_.selected) {
                    case Deploy: ctx.scenes->replace(std::make_unique<DeployScene>(ctx)); break;
                    case Quit:   ctx.quit = true; break;
                    default:     adjust(ctx, +1); break;   // ENTER cycles/increments
                }
                return;

            case IntentType::RotateView: ctx.rotateView(1); break;
            case IntentType::Fullscreen: ctx.toggleFullscreen(); break;
            case IntentType::MenuBack:
                ctx.scenes->push(std::make_unique<SettingsScene>("-", nullptr));
                break;
            default: break;
        }
    }
}

void SetupScene::draw(AppContext& ctx, bool) {
    buildMenu(ctx);
    const Battle& b = *ctx.battle;

    maps_.draw(b.map(), ctx.viewport);   // no cursor on this screen
    setup_.drawZones(ctx.viewport, deployment::playerZone(ctx.terrain),
                                   deployment::enemyZone(ctx.terrain));
    units_.draw(b, ctx.viewport, -1, {});
    setup_.drawConfigPanel(menu_, deployment::startPoints(ctx.terrain),
                           deployment::maxOwn(ctx.terrain),
                           deployment::maxEnemy(ctx.terrain));
}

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

// -------- button layout (logical coords, 1280x720 frame) --------

static constexpr int   GOBTN_W       = 220;
static constexpr int   GOBTN_H       = 56;
static constexpr int   GOBTN_GAP     = 40;
static constexpr int   GOBTN_Y       = 460;
static constexpr float GOBTN_HOVER_GROW = 4.0f;

Rectangle GameOverScene::buttonRect(int index) {
    int total = GOBTN_W * 2 + GOBTN_GAP;
    int startX = (1280 - total) / 2;
    int x = startX + index * (GOBTN_W + GOBTN_GAP);
    return Rectangle{ (float)x, (float)GOBTN_Y, (float)GOBTN_W, (float)GOBTN_H };
}

int GameOverScene::hoveredButton(Vector2 mouse) {
    for (int i = 0; i < 2; ++i)
        if (CheckCollisionPointRec(mouse, buttonRect(i))) return i;
    return -1;
}

void GameOverScene::restart(AppContext& ctx) {
    ctx.rebuildBattle();   // fresh armies for the next skirmish
    ctx.scenes->replace(std::make_unique<SetupScene>());
}

void GameOverScene::update(AppContext& ctx, const std::vector<Intent>& intents) {
    for (const Intent& in : intents) {
        switch (in.type) {
            case IntentType::Restart:  restart(ctx); return;
            case IntentType::MenuBack: ctx.quit = true; return;
            case IntentType::PointerClicked: {
                int h = hoveredButton(Vector2{ in.px, in.py });
                if (h == 0) { restart(ctx); return; }
                if (h == 1) { ctx.quit = true; return; }
                break;
            }
            default: break;
        }
    }
}

void GameOverScene::draw(AppContext& ctx, bool) {
    DrawTextHi("GAME OVER", 430, 220, 60, RED);
    DrawTextHi("Press R for a new battle, ESC to quit, or click below",
               290, 320, 18, LIGHTGRAY);

    const int hovered = hoveredButton(ctx.pointer());
    const char* labels[2] = { "NEW BATTLE", "QUIT" };
    for (int i = 0; i < 2; ++i) {
        Rectangle r = buttonRect(i);
        if (hovered == i) {
            r.x      -= GOBTN_HOVER_GROW;
            r.y      -= GOBTN_HOVER_GROW;
            r.width  += GOBTN_HOVER_GROW * 2;
            r.height += GOBTN_HOVER_GROW * 2;
        }
        drawButton(r, labels[i], hovered == i, 22);
    }
}

SettingsScene::SettingsScene(std::string contextLabel, ContextAction contextAction)
    : contextLabel_(std::move(contextLabel)), contextAction_(std::move(contextAction)) {}

// ---- menu contents ----

void SettingsScene::buildMain(const AppContext& ctx) {
    const auto& presets = resolutionPresets();
    const int idx = std::clamp(ctx.settings.presetIndex, 0, (int)presets.size() - 1);

    MenuItem res;  res.label = "Resolution";
    res.cells = { std::to_string(presets[idx].w) + " x " + std::to_string(presets[idx].h) };
    res.chevron = true;

    MenuItem fs;   fs.label = "Fullscreen";
    fs.cells = { ctx.settings.fullscreen ? "ON" : "OFF" };
    fs.valueColor = ctx.settings.fullscreen ? ORANGE : SKYBLUE;

    MenuItem view; view.label = "View angle";
    view.cells = { std::to_string((((ctx.settings.viewRotation % 4) + 4) % 4) * 90) + " deg" };

    MenuItem ctl;  ctl.label = "Controls";
    ctl.chevron = true;

    MenuItem ctxRow; ctxRow.label = contextLabel_;

    MenuItem quit; quit.label = "Quit Game"; quit.danger = true;

    main_.items = { res, fs, view, ctl, ctxRow, quit };
}

void SettingsScene::buildResolution(const AppContext& ctx) {
    const auto& presets = resolutionPresets();
    resolution_.items.clear();
    for (int i = 0; i < (int)presets.size(); ++i) {
        MenuItem it;
        it.label = std::to_string(presets[i].w) + " x " + std::to_string(presets[i].h);
        it.cells = { i == ctx.settings.presetIndex ? "(current)" : "" };
        it.valueColor = SKYBLUE;
        resolution_.items.push_back(std::move(it));
    }
}

void SettingsScene::buildControls(const AppContext& ctx) {
    controls_.items.clear();
    for (int i = 0; i < (int)Action::Count; ++i) {
        MenuItem it;
        it.label = KeyBindings::actionLabel((Action)i);
        for (int s = 0; s < KeyBindings::SLOTS; ++s)
            it.cells.push_back(KeyBindings::keyName(ctx.keys.get((Action)i, s)));
        controls_.items.push_back(std::move(it));
    }
    MenuItem reset; reset.label = "Reset to defaults"; reset.danger = true;
    controls_.items.push_back(std::move(reset));
    controls_.capturing = capturing_;
}

// ---- input ----

void SettingsScene::updateMain(AppContext& ctx, const std::vector<Intent>& intents) {
    buildMain(ctx);
    for (const Intent& in : intents) {
        switch (in.type) {
            case IntentType::MenuUp:   main_.move(-1); break;
            case IntentType::MenuDown: main_.move(+1); break;

            case IntentType::MenuConfirm:
                switch (main_.selected) {
                    case Item::Resolution:
                        mode_ = Mode::Resolution;
                        buildResolution(ctx);
                        resolution_.selected =
                            std::clamp(ctx.settings.presetIndex, 0, resolution_.count() - 1);
                        break;
                    case Item::Fullscreen:
                        // Toggle only here: no left/right path, so the value
                        // can't flip twice in one frame.
                        ctx.settings.fullscreen = !ctx.settings.fullscreen;
                        ctx.applyWindowSettings();
                        break;
                    case Item::ViewAngle:
                        ctx.rotateView(1);   // global setting: saved, applies to every map
                        break;
                    case Item::Controls:
                        mode_ = Mode::Controls;
                        controls_.selected = 0;
                        controls_.activeCell = 0;
                        capturing_ = false;
                        break;
                    case Item::ContextRow:
                        if (contextAction_) {
                            ctx.scenes->pop();
                            contextAction_(ctx);
                        }
                        break;
                    case Item::Quit:
                        ctx.quit = true;
                        ctx.scenes->pop();
                        break;
                    default: break;
                }
                return;

            case IntentType::MenuBack:
                ctx.scenes->pop();
                return;
            default: break;
        }
    }
}

void SettingsScene::updateResolution(AppContext& ctx, const std::vector<Intent>& intents) {
    buildResolution(ctx);
    for (const Intent& in : intents) {
        switch (in.type) {
            case IntentType::MenuUp:   resolution_.move(-1); break;
            case IntentType::MenuDown: resolution_.move(+1); break;
            case IntentType::MenuConfirm:
                ctx.settings.presetIndex = resolution_.selected;
                ctx.applyWindowSettings();
                mode_ = Mode::Main;
                return;
            case IntentType::MenuBack:
                mode_ = Mode::Main;
                return;
            default: break;
        }
    }
}

void SettingsScene::updateControls(AppContext& ctx, const std::vector<Intent>& intents) {
    buildControls(ctx);
    const int n = (int)Action::Count;   // controls_.selected == n is the reset row

    // Waiting for the new key. ESC cancels; anything else is bound.
    if (capturing_) {
        for (const Intent& in : intents)
            if (in.type == IntentType::MenuBack) { capturing_ = false; return; }
        int k = input::pressedKey();
        if (k != 0) {
            ctx.keys.set((Action)controls_.selected, controls_.activeCell, k);
            capturing_ = false;
            ctx.persistSettings();
        }
        return;
    }

    for (const Intent& in : intents) {
        switch (in.type) {
            case IntentType::MenuUp:   controls_.move(-1); break;
            case IntentType::MenuDown: controls_.move(+1); break;
            case IntentType::MenuLeft:
            case IntentType::MenuRight:
                controls_.activeCell = (controls_.activeCell + 1) % KeyBindings::SLOTS;
                break;

            case IntentType::MenuConfirm:
                if (controls_.selected == n) {
                    ctx.keys.resetDefaults();
                    ctx.persistSettings();
                } else {
                    capturing_ = true;
                }
                return;

            case IntentType::MenuDelete:
                if (controls_.selected < n) {
                    ctx.keys.clear((Action)controls_.selected, controls_.activeCell);
                    ctx.persistSettings();
                }
                break;

            case IntentType::MenuBack:
                mode_ = Mode::Main;
                return;
            default: break;
        }
    }
}

void SettingsScene::update(AppContext& ctx, const std::vector<Intent>& intents) {
    switch (mode_) {
        case Mode::Main:       updateMain(ctx, intents);       break;
        case Mode::Resolution: updateResolution(ctx, intents); break;
        case Mode::Controls:   updateControls(ctx, intents);   break;
    }
}

void SettingsScene::draw(AppContext& ctx, bool) {
    const int W = ctx.scaler.baseWidth(), H = ctx.scaler.baseHeight();
    switch (mode_) {
        case Mode::Main:       buildMain(ctx);       renderer_.drawMain(main_, W, H);             break;
        case Mode::Resolution: buildResolution(ctx); renderer_.drawResolution(resolution_, W, H); break;
        case Mode::Controls:   buildControls(ctx);   renderer_.drawControls(controls_, W, H);     break;
    }
}
