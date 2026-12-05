//routes/sceneRouter.hpp
#pragma once
#include <memory>
#include "models/MapData.hpp"
#include "controllers/battleSession.hpp"
#include "controllers/cursorController.hpp"
#include "controllers/settingsController.hpp"
#include "controllers/setupConfigController.hpp"
#include "controllers/deployController.hpp"
#include "controllers/battleInputController.hpp"
#include "controllers/gameOverController.hpp"
#include "views/components/mapView.hpp"
#include "views/components/unitView.hpp"
#include "views/components/hudView.hpp"
#include "views/components/configView.hpp"
#include "views/components/setupView.hpp"
#include "views/components/gameOverView.hpp"
#include "views/components/screenScaler.hpp"

// Flow: SetupConfig -> SetupDeploy -> Battle -> GameOver -> SetupConfig ...
// Settings is an overlay that can open on top of any of the first three.
enum class Scene { SetupConfig, SetupDeploy, Battle, Settings, GameOver };

// Thin scene switcher: it owns the views and controllers and wires them
// together per scene. All input logic lives in the controllers, all drawing
// in the views.
class sceneRouter {
public:
    explicit sceneRouter(const MapData& terrainMap);
    ~sceneRouter();

    void update();
    void draw();

    bool requestQuit() const { return requestQuit_; }

private:
    void updateScene();
    void updateSettingsScene();
    void drawSettingsOverlay();

    void rebuildPreview();   // new BattleSession from the setup, armies auto-placed
    void beginBattle();
    void restartGame();      // back to the setup screen
    void openSettings();
    void syncViewRotation();

    Scene scene_ = Scene::SetupConfig;
    Scene settingsReturn_ = Scene::Battle;   // where Settings returns to
    bool  requestQuit_ = false;

    MapData      originalMap_;               // terrain only
    screenScaler scaler_;

    // views (UI only)
    mapView      mapView_;
    unitView     unitView_;
    hudView      hudView_;
    configView   configView_;
    setupView    setupView_;
    gameOverView gameOverView_;

    // controllers (declaration order matters: later ones reference earlier ones)
    SettingsController      settings_;
    CursorController        cursor_;
    SetupConfigController   setupConfig_;
    DeployController        deploy_;
    BattleInputController   battleInput_;
    GameOverController      gameOver_;

    std::unique_ptr<BattleSession> session_;
};
