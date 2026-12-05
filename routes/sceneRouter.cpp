//routes/sceneRouter.cpp
#include "routes/sceneRouter.hpp"
#include "controllers/deployment.hpp"
#include "raylib.h"

// Area (logical coords) the map may occupy; the HUD column starts at x=840.
static constexpr int MAP_AREA_X = 30, MAP_AREA_Y = 50, MAP_AREA_W = 790, MAP_AREA_H = 640;

// -------- Constructor / destructor --------

sceneRouter::sceneRouter(const MapData& data)
    : originalMap_(data),
      scaler_(1280, 720),
      mapView_(56, 40, 60),
      setupConfig_(originalMap_, settings_),
      deploy_(originalMap_, settings_, cursor_),
      battleInput_(settings_, cursor_, mapView_, scaler_)
{
    mapView_.setMap(data.width, data.height,
                    MAP_AREA_X, MAP_AREA_Y, MAP_AREA_W, MAP_AREA_H);
    rebuildPreview();
    syncViewRotation();   // settings.json may have restored a rotation
}

sceneRouter::~sceneRouter() = default;

// -------- Helpers --------

void sceneRouter::syncViewRotation() {
    if (mapView_.rotation() != settings_.settings().viewRotation)
        mapView_.setRotation(settings_.settings().viewRotation);
}

void sceneRouter::rebuildPreview() {
    MapData d = deployment::buildBattleData(originalMap_, setupConfig_.config());
    session_  = std::make_unique<BattleSession>(d);
    deploy_.reset();
    cursor_.reset();
    cursor_.ensureInBounds(session_->game);
}

void sceneRouter::beginBattle() {
    deploy_.reset();
    session_->selection.deselect();
    scene_ = Scene::Battle;
    cursor_.ensureInBounds(session_->game);
}

void sceneRouter::restartGame() {
    scene_       = Scene::SetupConfig;
    requestQuit_ = false;
    settings_.open();          // resets menus / submenus / key capture
    setupConfig_.resetRow();
    rebuildPreview();
}

void sceneRouter::openSettings() {
    if (scene_ != Scene::Battle && scene_ != Scene::SetupConfig &&
        scene_ != Scene::SetupDeploy) return;
    settingsReturn_ = scene_;
    settings_.open();
    scene_ = Scene::Settings;
}

// -------- Update --------

void sceneRouter::update() {
    if ((IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL)) &&
        IsKeyPressed(KEY_Q)) {
        requestQuit_ = true;
    }
    if (requestQuit_) return;

    updateScene();
    syncViewRotation();   // a rotate hotkey / menu row may have changed it
}

void sceneRouter::updateSettingsScene() {
    switch (settings_.update()) {
        case SettingsResult::Close:
            scene_ = settingsReturn_;
            break;
        case SettingsResult::EndTurnOrBack:
            // Context row: End Turn in battle, Back to Setup while deploying.
            if (settingsReturn_ == Scene::Battle) {
                scene_ = Scene::Battle;
                session_->turn.endTurn();
            } else if (settingsReturn_ == Scene::SetupDeploy) {
                deploy_.reset();
                scene_ = Scene::SetupConfig;
            }
            break;
        case SettingsResult::Quit:
            scene_ = settingsReturn_;
            requestQuit_ = true;
            break;
        case SettingsResult::None:
            break;
    }
}

void sceneRouter::updateScene() {
    switch (scene_) {
        case Scene::Settings:
            updateSettingsScene();
            return;

        case Scene::GameOver:
            switch (gameOver_.update(scaler_)) {
                case GameOverResult::Restart: restartGame(); break;
                case GameOverResult::Quit:    requestQuit_ = true; break;
                case GameOverResult::None:    break;
            }
            return;

        case Scene::SetupConfig:
            switch (setupConfig_.update()) {
                case SetupConfigResult::SetupChanged:  rebuildPreview(); break;
                case SetupConfigResult::GoDeploy:      deploy_.reset(); scene_ = Scene::SetupDeploy; break;
                case SetupConfigResult::Quit:          requestQuit_ = true; break;
                case SetupConfigResult::OpenSettings:  openSettings(); break;
                case SetupConfigResult::None:          break;
            }
            return;

        case Scene::SetupDeploy:
            switch (deploy_.update(*session_, mapView_, scaler_)) {
                case DeployResult::BeginBattle:  beginBattle(); break;
                case DeployResult::BackToSetup:  deploy_.reset(); scene_ = Scene::SetupConfig; break;
                case DeployResult::OpenSettings: openSettings(); break;
                case DeployResult::None:         break;
            }
            return;

        case Scene::Battle:
            if (battleInput_.update(*session_) == BattleInputResult::OpenSettings)
                openSettings();
            if (session_->turn.phase() == Phase::BattleOver || session_->game.isGameOver())
                scene_ = Scene::GameOver;
            return;
    }
}

// -------- Draw --------

void sceneRouter::drawSettingsOverlay() {
    const int w = scaler_.baseWidth(), h = scaler_.baseHeight();
    const ScreenSettings& pv = settings_.preview();

    if (settings_.inControlsSubmenu())
        configView_.drawControlsSubmenu(settings_.keys(), settings_.controlsRow(),
                                        settings_.controlsSlot(), settings_.capturingKey(), w, h);
    else if (settings_.inResolutionSubmenu())
        configView_.drawResolutionSubmenu(settings_.resolutionSubIndex(),
                                          pv.presetIndex, pv.fullscreen, w, h);
    else
        configView_.draw(settings_.item(), pv.presetIndex, pv.fullscreen, pv.viewRotation,
                         settingsReturn_ == Scene::Battle      ? "End Turn" :
                         settingsReturn_ == Scene::SetupDeploy ? "Back to Setup" : "-",
                         w, h);
}

void sceneRouter::draw() {
    scaler_.beginVirtual();

    // While Settings is open, draw whatever screen it was opened over.
    const Scene base = (scene_ == Scene::Settings) ? settingsReturn_ : scene_;

    if (base != Scene::GameOver) {
        const Game& game = session_->game;
        const bool setup = (base == Scene::SetupConfig || base == Scene::SetupDeploy);
        const bool showCursor = (base != Scene::SetupConfig);

        mapView_.draw(game, showCursor ? cursor_.gx() : -1, showCursor ? cursor_.gy() : -1);

        if (setup)
            setupView_.drawZones(game, mapView_,
                                 deployment::playerZone(originalMap_),
                                 deployment::enemyZone(originalMap_));

        unitView_.draw(*session_, mapView_);

        if (setup) {
            setupView_.drawHeld(game, mapView_, deploy_.heldUnitId());
            const int sp = deployment::startPoints(originalMap_);
            if (base == Scene::SetupConfig) {
                setupView_.drawConfigPanel(setupConfig_.config(), setupConfig_.row(), sp,
                                           deployment::maxOwn(originalMap_),
                                           deployment::maxEnemy(originalMap_));
            } else {
                Vector2 v = realToVirtual(GetMousePosition(), scaler_.baseWidth(), scaler_.baseHeight());
                bool hov     = CheckCollisionPointRec(v, setupView::beginButtonRect());
                bool backHov = CheckCollisionPointRec(v, setupView::backButtonRect());
                setupView_.drawDeployPanel(game, deploy_.heldUnitId(),
                                           settings_.settings().viewRotation,
                                           settings_.keys(), sp, hov, backHov);
            }
        } else {
            hudView_.draw(*session_);
            if (cursor_.active() && scene_ == Scene::Battle)
                hudView_.drawHoverPreview(*session_, cursor_.gx(), cursor_.gy());
        }

        if (scene_ == Scene::Settings) drawSettingsOverlay();
    } else {
        gameOverView_.draw(gameOver_.hoveredButton(scaler_));
    }

    scaler_.endVirtual();
}
