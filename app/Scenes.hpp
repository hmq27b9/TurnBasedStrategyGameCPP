//app/Scenes.hpp
#pragma once
#include "app/App.hpp"
#include "ui/BoardRenderer.hpp"
#include "ui/ScreenRenderers.hpp"
#include "ui/Display.hpp"
#include "core/Battle.hpp"
#include <memory>
#include <vector>
#include "raylib.h"
#include <functional>
#include <string>

// Pre-battle: choose the size of both forces. Flow: Setup -> Deploy -> Battle.
class SetupScene : public Scene {
public:
    void update(AppContext& ctx, const std::vector<Intent>& intents) override;
    void draw(AppContext& ctx, bool onTop) override;

private:
    enum Row { OwnUnits = 0, EnemyUnits = 1, Deploy = 2, Quit = 3, RowCount = 4 };

    void buildMenu(const AppContext& ctx);
    void adjust(AppContext& ctx, int delta);

    Menu menu_;
    MapRenderer  maps_;
    UnitRenderer units_;
    SetupRenderer setup_;
};

// Rearrange your units on the start points: pick one up, then click a start
// point to move it (or another unit to swap).
class DeployScene : public Scene {
public:
    explicit DeployScene(AppContext& ctx);

    void update(AppContext& ctx, const std::vector<Intent>& intents) override;
    void draw(AppContext& ctx, bool onTop) override;

private:
    void activate(AppContext& ctx, int gx, int gy);
    void beginBattle(AppContext& ctx);
    void backToSetup(AppContext& ctx);

    std::shared_ptr<Battle> battle_;
    Cursor cursor_;
    int heldUnitId_ = -1;

    MapRenderer  maps_;
    UnitRenderer units_;
    SetupRenderer setup_;
};

// The battle itself. Owns everything that is UI state: the cursor, which
// unit is selected, and the cached move-range highlight. The Battle only
// ever sees validated commands.
class BattleScene : public Scene {
public:
    BattleScene(std::shared_ptr<Battle> battle, Cursor cursor);

    void update(AppContext& ctx, const std::vector<Intent>& intents) override;
    void draw(AppContext& ctx, bool onTop) override;

    void endTurn();   // also used by the Settings "End Turn" row

private:
    void activateTile(int gx, int gy);   // what "click / Confirm on this tile" means
    void select(int unitId);
    void deselect();
    void selectNextReady();
    void refreshReach();                 // recompute the cached move highlight

    std::shared_ptr<Battle> battle_;
    Cursor cursor_;
    int selectedId_ = -1;
    std::vector<TilePos> reach_;         // reachable tiles of the selected unit

    MapRenderer  maps_;
    UnitRenderer units_;
    HudRenderer  hud_;
};

class GameOverScene : public Scene {
public:
    void update(AppContext& ctx, const std::vector<Intent>& intents) override;
    void draw(AppContext& ctx, bool onTop) override;

private:
    static Rectangle buttonRect(int index);   // 0 = NEW BATTLE, 1 = QUIT
    static int hoveredButton(Vector2 logicalMouse);
    void restart(AppContext& ctx);
};

// Overlay pushed on top of Setup / Deploy / Battle. Everything it changes is
// applied (and saved) immediately, so there is no separate "preview" copy.
class SettingsScene : public Scene {
public:
    using ContextAction = std::function<void(AppContext&)>;

    // The 5th row is context-sensitive: `contextLabel` is its text and
    // `contextAction` (may be null) runs after the overlay closes.
    SettingsScene(std::string contextLabel, ContextAction contextAction);

    void update(AppContext& ctx, const std::vector<Intent>& intents) override;
    void draw(AppContext& ctx, bool onTop) override;
    bool isOverlay() const override { return true; }

private:
    enum class Mode { Main, Resolution, Controls };
    enum Item { Resolution = 0, Fullscreen, ViewAngle, Controls, ContextRow, Quit, ItemCount };

    void buildMain(const AppContext& ctx);
    void buildResolution(const AppContext& ctx);
    void buildControls(const AppContext& ctx);

    void updateMain(AppContext& ctx, const std::vector<Intent>& intents);
    void updateResolution(AppContext& ctx, const std::vector<Intent>& intents);
    void updateControls(AppContext& ctx, const std::vector<Intent>& intents);

    Mode mode_ = Mode::Main;
    std::string contextLabel_;
    ContextAction contextAction_;

    Menu main_, resolution_, controls_;
    bool capturing_ = false;   // controls: waiting for the new key

    SettingsRenderer renderer_;
};
