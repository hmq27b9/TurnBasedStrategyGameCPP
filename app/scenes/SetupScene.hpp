//app/scenes/SetupScene.hpp
#pragma once
#include "app/Scene.hpp"
#include "ui/MapRenderer.hpp"
#include "ui/SetupRenderer.hpp"
#include "ui/UnitRenderer.hpp"
#include "ui/widgets/Menu.hpp"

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
