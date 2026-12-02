//routes/generalRoute.hpp
#pragma once
#include <memory>
#include "models/Game.hpp"
#include "controllers/generalController.hpp"
#include "controllers/keyBindings.hpp"
#include "controllers/deployment.hpp"
#include "views/components/mapView.hpp"
#include "views/components/unitView.hpp"
#include "views/components/hudView.hpp"
#include "views/components/configView.hpp"
#include "views/components/setupView.hpp"
#include "views/components/screenScaler.hpp"

// Flow: SetupConfig -> SetupDeploy -> Battle -> GameOver -> SetupConfig ...
// Settings is an overlay that can open on top of any of the first three.
enum class Scene { SetupConfig, SetupDeploy, Battle, Settings, GameOver };

class generalRoute {
public:
    explicit generalRoute(const MapData& terrainMap);
    ~generalRoute();

    void update();
    void draw();

    bool requestQuit() const { return requestQuit_; }

    int cursorGx() const { return cursorGx_; }
    int cursorGy() const { return cursorGy_; }

private:
    // input / cursor
    bool mouseTile(int& gx, int& gy) const;
    void trackMouseCursor();
    void handleKeyboardInput();
    void handleSetupConfigInput();
    void handleDeployInput();
    void handleSettingsInput();
    void handleResolutionSubmenuInput();
    void handleControlsSubmenuInput();
    void handleGameOverInput();
    void moveCursor(int screenDx, int screenDy);   // in SCREEN space
    void ensureCursorInBounds();

    // setup / deployment
    void rebuildPreview();            // new Game from setup_ with armies auto-placed
    void adjustSetup(int delta);
    void deployActivate(int gx, int gy);
    void beginBattle();
    void rotateView(int quarterTurns);

    // settings overlay
    void openSettings();
    void closeSettings(bool apply);
    void applySettings(int presetIndex, bool fullscreen);
    void toggleFullscreen();
    void persistSettings();   // writes settings.json (screen + key bindings)

    void restartGame();       // back to the setup screen
    Vector2 gameOverButtonCenter(int index) const;
    Rectangle gameOverButtonRect(int index) const;
    int     gameOverHoveredButton() const;

    Scene scene_ = Scene::SetupConfig;
    Scene settingsReturn_ = Scene::Battle;   // where Settings returns to
    bool  requestQuit_ = false;
    int cursorGx_ = -1, cursorGy_ = -1;      // MAP coordinates

    MapData     originalMap_;                // terrain only
    SetupConfig setup_;
    int setupRow_    = 0;                    // SetupRow cast to int
    int heldUnitId_  = -1;                   // unit picked up during deployment

    std::unique_ptr<Game>              game_;
    std::unique_ptr<generalController> controller_;
    std::unique_ptr<mapView>           mapView_;
    std::unique_ptr<unitView>          unitView_;
    std::unique_ptr<hudView>           hudView_;
    std::unique_ptr<configView>        configView_;
    std::unique_ptr<setupView>         setupView_;
    std::unique_ptr<screenScaler>      scaler_;

    ScreenSettings settings_;
    ScreenSettings settingsPreview_;

    KeyBindings keys_;
    bool controlsSubmenu_ = false;   // true while the key-binding editor is open
    int  controlsRow_     = 0;       // 0..Action::Count-1 = action, Count = reset row
    int  controlsSlot_    = 0;       // 0 = primary, 1 = secondary
    bool capturingKey_    = false;   // waiting for the next key press to bind

    int  settingsItem_ = 0;          // SettingsItem cast to int
    bool resolutionSubmenu_ = false; // true while the resolution submenu is open
    int  resolutionSubIndex_ = 0;    // index inside the submenu
};
