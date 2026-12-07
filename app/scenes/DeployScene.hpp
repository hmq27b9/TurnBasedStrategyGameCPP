//app/scenes/DeployScene.hpp
#pragma once
#include "app/Cursor.hpp"
#include "app/Scene.hpp"
#include "core/Battle.hpp"
#include "ui/MapRenderer.hpp"
#include "ui/SetupRenderer.hpp"
#include "ui/UnitRenderer.hpp"
#include <memory>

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
