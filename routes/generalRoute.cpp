//routes/generalRoute.cpp
#include "routes/generalRoute.hpp"
#include "controllers/settingsStore.hpp"
#include "raylib.h"
#include "views/components/screenScaler.hpp"
#include <algorithm>
#include <cmath>

// -------- Game-over button layout (logical coords, 1280x720 frame) --------

static constexpr int   GOBTN_W       = 220;
static constexpr int   GOBTN_H       = 56;
static constexpr int   GOBTN_GAP     = 40;
static constexpr int   GOBTN_Y       = 460;
static constexpr float GOBTN_HOVER_GROW = 4.0f;

// Area (logical coords) the map may occupy; the HUD column starts at x=840.
static constexpr int MAP_AREA_X = 30, MAP_AREA_Y = 50, MAP_AREA_W = 790, MAP_AREA_H = 640;

Rectangle generalRoute::gameOverButtonRect(int index) const {
    int total = GOBTN_W * 2 + GOBTN_GAP;
    int startX = (1280 - total) / 2;
    int x = startX + index * (GOBTN_W + GOBTN_GAP);
    return Rectangle{ (float)x, (float)GOBTN_Y,
                      (float)GOBTN_W, (float)GOBTN_H };
}

Vector2 generalRoute::gameOverButtonCenter(int index) const {
    Rectangle r = gameOverButtonRect(index);
    return Vector2{ r.x + r.width / 2, r.y + r.height / 2 };
}

int generalRoute::gameOverHoveredButton() const {
    Vector2 mouse = realToVirtual(GetMousePosition(),
                                  scaler_->baseWidth(),
                                  scaler_->baseHeight());
    for (int i = 0; i < 2; ++i) {
        Rectangle r = gameOverButtonRect(i);
        if (CheckCollisionPointRec(mouse, r)) return i;
    }
    return -1;
}

// -------- Constructor / destructor --------

generalRoute::generalRoute(const MapData& data) : originalMap_(data) {
    mapView_    = std::make_unique<mapView>(56, 40, 60);
    unitView_   = std::make_unique<unitView>();
    hudView_    = std::make_unique<hudView>();
    configView_ = std::make_unique<configView>();
    setupView_  = std::make_unique<setupView>();
    scaler_     = std::make_unique<screenScaler>(1280, 720);

    mapView_->setMap(data.width, data.height,
                     MAP_AREA_X, MAP_AREA_Y, MAP_AREA_W, MAP_AREA_H);
    deployment::clampConfig(originalMap_, setup_);
    rebuildPreview();

    // Restore settings from the previous session (settings.json), if any.
    if (settingsStore::load(settings_, keys_)) {
        settingsPreview_ = settings_;
        mapView_->setRotation(settings_.viewRotation);
        applySettings(settings_.presetIndex, settings_.fullscreen);
    }
}

generalRoute::~generalRoute() = default;

// -------- Cursor (map coordinates; movement is screen-relative) --------

void generalRoute::ensureCursorInBounds() {
    const Map& m = game_->map();
    if (!m.inBounds(cursorGx_, cursorGy_)) {
        for (const auto& u : game_->ownInfantry())
            if (u.isAlive()) { cursorGx_ = u.gridX; cursorGy_ = u.gridY; return; }
        cursorGx_ = m.width()  / 2;
        cursorGy_ = m.height() / 2;
    }
}

void generalRoute::moveCursor(int dsx, int dsy) {
    const Map& m = game_->map();
    if (!m.inBounds(cursorGx_, cursorGy_)) { ensureCursorInBounds(); return; }
    int gx = cursorGx_, gy = cursorGy_;
    if (mapView_->stepOnScreen(gx, gy, dsx, dsy)) { cursorGx_ = gx; cursorGy_ = gy; }
}

bool generalRoute::mouseTile(int& gx, int& gy) const {
    Vector2 v = realToVirtual(GetMousePosition(), scaler_->baseWidth(), scaler_->baseHeight());
    return mapView_->tileFromPoint(v.x, v.y, gx, gy);
}

void generalRoute::trackMouseCursor() {
    int gx, gy;
    if (mouseTile(gx, gy)) { cursorGx_ = gx; cursorGy_ = gy; }
}

// -------- Setup / deployment --------

void generalRoute::rebuildPreview() {
    MapData d   = deployment::buildBattleData(originalMap_, setup_);
    game_       = std::make_unique<Game>(d);
    controller_ = std::make_unique<generalController>(*game_);
    heldUnitId_ = -1;
    cursorGx_   = -1;
    cursorGy_   = -1;
    ensureCursorInBounds();
}

void generalRoute::rotateView(int quarterTurns) {
    settings_.viewRotation = (((settings_.viewRotation + quarterTurns) % 4) + 4) % 4;
    settingsPreview_.viewRotation = settings_.viewRotation;
    mapView_->setRotation(settings_.viewRotation);
    persistSettings();
}

void generalRoute::adjustSetup(int delta) {
    switch ((SetupRow)setupRow_) {
        case SetupRow::OwnUnits:   setup_.ownCount   += delta;   break;
        case SetupRow::EnemyUnits: setup_.enemyCount += delta;   break;
        default: return;
    }
    deployment::clampConfig(originalMap_, setup_);
    rebuildPreview();
}

// Pick up a unit, then click a start point to move it (or another unit to swap).
void generalRoute::deployActivate(int gx, int gy) {
    if (!game_->map().inBounds(gx, gy)) return;

    UnitOwnInfantryLine* at = nullptr;
    for (auto& u : game_->ownInfantry())
        if (u.isAlive() && u.gridX == gx && u.gridY == gy) { at = &u; break; }

    if (heldUnitId_ == -1) {
        if (at) heldUnitId_ = at->id;
        return;
    }

    UnitOwnInfantryLine* held = game_->ownById(heldUnitId_);
    if (!held) { heldUnitId_ = -1; return; }
    if (at == held) { heldUnitId_ = -1; return; }          // click again = drop

    ZoneRect zone = deployment::playerZone(originalMap_);
    if (!zone.contains(gx, gy)) return;                    // only start points

    if (at) {
        std::swap(at->gridX, held->gridX);
        std::swap(at->gridY, held->gridY);
    } else if (!game_->tileOccupied(gx, gy)) {
        held->gridX = gx; held->gridY = gy;
    } else {
        return;
    }
    heldUnitId_ = -1;
}

void generalRoute::beginBattle() {
    heldUnitId_ = -1;
    game_->selectedUnitId = -1;
    scene_ = Scene::Battle;
    ensureCursorInBounds();
}

void generalRoute::restartGame() {
    scene_        = Scene::SetupConfig;
    requestQuit_  = false;
    settingsItem_ = 0;
    setupRow_     = 0;
    resolutionSubmenu_  = false;
    resolutionSubIndex_ = 0;
    controlsSubmenu_    = false;
    capturingKey_       = false;
    rebuildPreview();
}

// -------- Keyboard / settings / game over --------

void generalRoute::handleSetupConfigInput() {
    const int rows = (int)SetupRow::Count;

    if (IsKeyPressed(KEY_UP)   || IsKeyPressed(KEY_W)) setupRow_ = (setupRow_ - 1 + rows) % rows;
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) setupRow_ = (setupRow_ + 1) % rows;

    int delta = 0;
    if (IsKeyPressed(KEY_LEFT)  || IsKeyPressed(KEY_A)) delta = -1;
    if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) delta =  1;
    if (delta) adjustSetup(delta);

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
        switch ((SetupRow)setupRow_) {
            case SetupRow::Deploy:
                heldUnitId_ = -1;
                scene_ = Scene::SetupDeploy;
                break;
            case SetupRow::Quit:
                requestQuit_ = true;
                break;
            default:
                adjustSetup(+1);   // ENTER cycles/increments the selected value
                break;
        }
        return;
    }

    if (keys_.pressed(Action::RotateView)) rotateView(1);
    if (IsKeyPressed(KEY_ESCAPE))          openSettings();
    if (keys_.pressed(Action::Fullscreen)) toggleFullscreen();
}

void generalRoute::handleDeployInput() {
    Vector2 md = GetMouseDelta();
    if (md.x != 0.0f || md.y != 0.0f) trackMouseCursor();

    if (keys_.pressed(Action::MoveLeft))  moveCursor(-1,  0);
    if (keys_.pressed(Action::MoveRight)) moveCursor( 1,  0);
    if (keys_.pressed(Action::MoveUp))    moveCursor( 0, -1);
    if (keys_.pressed(Action::MoveDown))  moveCursor( 0,  1);

    if (keys_.pressed(Action::Confirm))
        deployActivate(cursorGx_, cursorGy_);

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        Vector2 v = realToVirtual(GetMousePosition(), scaler_->baseWidth(), scaler_->baseHeight());
        if (CheckCollisionPointRec(v, setupView::beginButtonRect())) {
            beginBattle();
            return;
        }
        if (CheckCollisionPointRec(v, setupView::backButtonRect())) {
            heldUnitId_ = -1;
            scene_ = Scene::SetupConfig;
            return;
        }
        int gx, gy;
        if (mouseTile(gx, gy)) { cursorGx_ = gx; cursorGy_ = gy; deployActivate(gx, gy); }
    }

    if (keys_.pressed(Action::EndTurn))    { beginBattle(); return; }
    if (keys_.pressed(Action::RotateView)) rotateView(1);
    if (IsKeyPressed(KEY_ESCAPE))          openSettings();
    if (keys_.pressed(Action::Fullscreen)) toggleFullscreen();
}

void generalRoute::handleKeyboardInput() {
    if (keys_.pressed(Action::MoveLeft))  moveCursor(-1,  0);
    if (keys_.pressed(Action::MoveRight)) moveCursor( 1,  0);
    if (keys_.pressed(Action::MoveUp))    moveCursor( 0, -1);
    if (keys_.pressed(Action::MoveDown))  moveCursor( 0,  1);

    if (keys_.pressed(Action::Confirm)) {
        if (cursorGx_ >= 0 && cursorGy_ >= 0)
            controller_->onTileActivated(cursorGx_, cursorGy_);
    }
    if (keys_.pressed(Action::EndTurn))    controller_->onEndTurnPressed();
    if (keys_.pressed(Action::NextUnit))   controller_->selectNextReadyUnit();
    if (keys_.pressed(Action::RotateView)) rotateView(1);
    if (IsKeyPressed(KEY_ESCAPE))          openSettings();   // fixed: never rebindable
    if (keys_.pressed(Action::Fullscreen)) toggleFullscreen();
}

void generalRoute::handleSettingsInput() {
    int itemCount = (int)SettingsItem::Count;

    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W))
        settingsItem_ = (settingsItem_ - 1 + itemCount) % itemCount;
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S))
        settingsItem_ = (settingsItem_ + 1) % itemCount;

    SettingsItem cur = (SettingsItem)settingsItem_;

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
        switch (cur) {
            case SettingsItem::Resolution:
                resolutionSubmenu_  = true;
                resolutionSubIndex_ = 0;
                break;
            case SettingsItem::Fullscreen:
                // Toggle only here — no ←/→ path, so the value can't
                // flip twice in one frame.
                settingsPreview_.fullscreen = !settingsPreview_.fullscreen;
                settings_.fullscreen = settingsPreview_.fullscreen;
                applySettings(settings_.presetIndex, settings_.fullscreen);
                break;
            case SettingsItem::ViewAngle:
                rotateView(1);   // global setting: saved, applies to every map
                break;
            case SettingsItem::Controls:
                controlsSubmenu_ = true;
                controlsRow_     = 0;
                controlsSlot_    = 0;
                capturingKey_    = false;
                break;
            case SettingsItem::EndTurn:
                // Context row: End Turn in battle, Back to Setup while deploying.
                if (settingsReturn_ == Scene::Battle) {
                    scene_ = Scene::Battle;
                    controller_->onEndTurnPressed();
                } else if (settingsReturn_ == Scene::SetupDeploy) {
                    heldUnitId_ = -1;
                    scene_ = Scene::SetupConfig;
                }
                break;
            case SettingsItem::Quit:
                scene_ = settingsReturn_;
                requestQuit_ = true;
                break;
            default: break;
        }
        return;
    }

    if (IsKeyPressed(KEY_ESCAPE)) {
        settingsPreview_ = settings_;
        scene_ = settingsReturn_;
    }
}

void generalRoute::handleResolutionSubmenuInput() {
    const auto& presets = resolutionPresets();
    int n = (int)presets.size();

    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W))
        resolutionSubIndex_ = (resolutionSubIndex_ - 1 + n) % n;
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S))
        resolutionSubIndex_ = (resolutionSubIndex_ + 1) % n;

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
        settingsPreview_.presetIndex = resolutionSubIndex_;
        settings_ = settingsPreview_;
        applySettings(settings_.presetIndex, settings_.fullscreen);
        resolutionSubmenu_ = false;
    }

    if (IsKeyPressed(KEY_ESCAPE)) {
        resolutionSubmenu_ = false;
    }
}

void generalRoute::handleControlsSubmenuInput() {
    const int n    = (int)Action::Count;
    const int rows = n + 1;   // + "Reset to defaults"

    // Waiting for the new key. ESC cancels; anything else is bound.
    if (capturingKey_) {
        if (IsKeyPressed(KEY_ESCAPE)) { capturingKey_ = false; return; }
        int k = GetKeyPressed();
        if (k != 0) {
            keys_.set((Action)controlsRow_, controlsSlot_, k);
            capturingKey_ = false;
            persistSettings();
        }
        return;
    }

    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W))
        controlsRow_ = (controlsRow_ - 1 + rows) % rows;
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S))
        controlsRow_ = (controlsRow_ + 1) % rows;
    if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A) ||
        IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D))
        controlsSlot_ = (controlsSlot_ + 1) % KeyBindings::SLOTS;

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
        if (controlsRow_ == n) {
            keys_.resetDefaults();
            persistSettings();
        } else {
            capturingKey_ = true;
        }
        return;
    }

    if ((IsKeyPressed(KEY_BACKSPACE) || IsKeyPressed(KEY_DELETE)) && controlsRow_ < n) {
        keys_.clear((Action)controlsRow_, controlsSlot_);
        persistSettings();
    }

    if (IsKeyPressed(KEY_ESCAPE)) controlsSubmenu_ = false;
}

void generalRoute::handleGameOverInput() {
    if (IsKeyPressed(KEY_R)) restartGame();
    if (IsKeyPressed(KEY_ESCAPE)) requestQuit_ = true;

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        int hovered = gameOverHoveredButton();
        if (hovered == 0) restartGame();
        else if (hovered == 1) requestQuit_ = true;
    }
}

// -------- Settings --------

void generalRoute::openSettings() {
    if (scene_ != Scene::Battle && scene_ != Scene::SetupConfig &&
        scene_ != Scene::SetupDeploy) return;
    settingsReturn_ = scene_;
    settingsPreview_ = settings_;
    settingsItem_ = 0;
    resolutionSubmenu_  = false;
    resolutionSubIndex_ = 0;
    controlsSubmenu_    = false;
    capturingKey_       = false;
    scene_ = Scene::Settings;
}

void generalRoute::closeSettings(bool apply) {
    if (scene_ != Scene::Settings) return;
    if (apply) {
        settings_ = settingsPreview_;
        applySettings(settings_.presetIndex, settings_.fullscreen);
    }
    resolutionSubmenu_ = false;
    scene_ = settingsReturn_;
}

void generalRoute::persistSettings() {
    settingsStore::save(settings_, keys_);
}

void generalRoute::toggleFullscreen() {
    ToggleFullscreen();
    settings_.fullscreen        = IsWindowFullscreen();
    settingsPreview_.fullscreen = settings_.fullscreen;
    persistSettings();
}

void generalRoute::applySettings(int presetIndex, bool fullscreen) {
    const auto& presets = resolutionPresets();
    if (presetIndex < 0) presetIndex = 0;
    if (presetIndex >= (int)presets.size()) presetIndex = (int)presets.size() - 1;
    const ResolutionPreset& p = presets[presetIndex];

    if (fullscreen) {
        if (IsWindowFullscreen()) ToggleFullscreen();
        SetWindowSize(p.w, p.h);
        if (!IsWindowFullscreen()) ToggleFullscreen();
    } else {
        if (IsWindowFullscreen()) ToggleFullscreen();
        SetWindowSize(p.w, p.h);
    }

    // Persist so the next playthrough starts with the same settings.
    persistSettings();
}

// -------- Main loop hooks --------

void generalRoute::update() {
    if ((IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL)) &&
        IsKeyPressed(KEY_Q)) {
        requestQuit_ = true;
    }
    if (requestQuit_) return;

    if (scene_ == Scene::Settings) {
        if (controlsSubmenu_)        handleControlsSubmenuInput();
        else if (resolutionSubmenu_) handleResolutionSubmenuInput();
        else                         handleSettingsInput();
        return;
    }
    if (scene_ == Scene::GameOver)   { handleGameOverInput();       return; }
    if (scene_ == Scene::SetupConfig) { handleSetupConfigInput();   return; }
    if (scene_ == Scene::SetupDeploy) { handleDeployInput();        return; }

    // ---- Battle ----
    // The cursor follows the mouse only while the mouse is actually moving,
    // so keyboard navigation isn't overwritten every frame by a resting mouse.
    Vector2 md = GetMouseDelta();
    if (md.x != 0.0f || md.y != 0.0f) trackMouseCursor();

    handleKeyboardInput();

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        int gx, gy;
        if (mouseTile(gx, gy)) {
            cursorGx_ = gx; cursorGy_ = gy;   // a click re-syncs the cursor
            controller_->onTileActivated(gx, gy);
        }
    }

    if (controller_->phase() == Phase::BattleOver || game_->isGameOver())
        scene_ = Scene::GameOver;
}

// -------- Draw --------

static void drawButton(Rectangle r, const char* label, bool hovered) {
    Color fill    = hovered ? Color{  80, 140, 200, 255 } : Color{ 50,  60,  80, 255 };
    Color outline = hovered ? SKYBLUE                    : GOLD;
    DrawRectangleRec(r, fill);
    DrawRectangleLinesEx(r, 2.0f, outline);

    int fs = 22;
    int tw = MeasureText(label, fs);
    int tx = (int)(r.x + (r.width  - tw) / 2);
    int ty = (int)(r.y + (r.height - fs) / 2);
    DrawTextHi(label, tx, ty, fs, RAYWHITE);
}

void generalRoute::draw() {
    scaler_->beginVirtual();

    // While Settings is open, draw whatever screen it was opened over.
    const Scene base = (scene_ == Scene::Settings) ? settingsReturn_ : scene_;

    if (base != Scene::GameOver) {
        const bool setup = (base == Scene::SetupConfig || base == Scene::SetupDeploy);
        const bool showCursor = (base != Scene::SetupConfig);

        mapView_->draw(*game_, showCursor ? cursorGx_ : -1, showCursor ? cursorGy_ : -1);

        if (setup)
            setupView_->drawZones(*game_, *mapView_,
                                  deployment::playerZone(originalMap_),
                                  deployment::enemyZone(originalMap_));

        unitView_->draw(*game_, *mapView_, *controller_);

        if (setup) {
            setupView_->drawHeld(*game_, *mapView_, heldUnitId_);
            const int sp = deployment::startPoints(originalMap_);
            if (base == Scene::SetupConfig) {
                setupView_->drawConfigPanel(setup_, setupRow_, sp,
                                            deployment::maxOwn(originalMap_),
                                            deployment::maxEnemy(originalMap_));
            } else {
                Vector2 v = realToVirtual(GetMousePosition(), scaler_->baseWidth(), scaler_->baseHeight());
                bool hov     = CheckCollisionPointRec(v, setupView::beginButtonRect());
                bool backHov = CheckCollisionPointRec(v, setupView::backButtonRect());
                setupView_->drawDeployPanel(*game_, heldUnitId_, settings_.viewRotation,
                                            keys_, sp, hov, backHov);
            }
        } else {
            hudView_->draw(*game_, *controller_);
            if (cursorGx_ >= 0 && scene_ == Scene::Battle)
                hudView_->drawHoverPreview(*game_, *controller_, cursorGx_, cursorGy_);
        }

        if (scene_ == Scene::Settings) {
            if (controlsSubmenu_)
                configView_->drawControlsSubmenu(
                    keys_, controlsRow_, controlsSlot_, capturingKey_,
                    scaler_->baseWidth(), scaler_->baseHeight());
            else if (resolutionSubmenu_)
                configView_->drawResolutionSubmenu(
                    resolutionSubIndex_,
                    settingsPreview_.presetIndex,
                    settingsPreview_.fullscreen,
                    scaler_->baseWidth(), scaler_->baseHeight());
            else
                configView_->draw(settingsItem_,
                                  settingsPreview_.presetIndex,
                                  settingsPreview_.fullscreen,
                                  settingsPreview_.viewRotation,
                                  settingsReturn_ == Scene::Battle      ? "End Turn" :
                                  settingsReturn_ == Scene::SetupDeploy ? "Back to Setup" : "-",
                                  scaler_->baseWidth(), scaler_->baseHeight());
        }
    } else {
        DrawTextHi("GAME OVER", 430, 220, 60, RED);
        DrawTextHi("Press R for a new battle, ESC to quit, or click below",
                   290, 320, 18, LIGHTGRAY);

        int hovered = gameOverHoveredButton();

        Rectangle r0 = gameOverButtonRect(0);
        if (hovered == 0) {
            r0.x      -= GOBTN_HOVER_GROW;
            r0.y      -= GOBTN_HOVER_GROW;
            r0.width  += GOBTN_HOVER_GROW * 2;
            r0.height += GOBTN_HOVER_GROW * 2;
        }
        drawButton(r0, "NEW BATTLE", hovered == 0);

        Rectangle r1 = gameOverButtonRect(1);
        if (hovered == 1) {
            r1.x      -= GOBTN_HOVER_GROW;
            r1.y      -= GOBTN_HOVER_GROW;
            r1.width  += GOBTN_HOVER_GROW * 2;
            r1.height += GOBTN_HOVER_GROW * 2;
        }
        drawButton(r1, "QUIT", hovered == 1);
    }

    scaler_->endVirtual();
}
