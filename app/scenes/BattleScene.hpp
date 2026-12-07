//app/scenes/BattleScene.hpp
#pragma once
#include "app/Cursor.hpp"
#include "app/Scene.hpp"
#include "core/Battle.hpp"
#include "ui/HudRenderer.hpp"
#include "ui/MapRenderer.hpp"
#include "ui/UnitRenderer.hpp"
#include <memory>
#include <vector>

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
