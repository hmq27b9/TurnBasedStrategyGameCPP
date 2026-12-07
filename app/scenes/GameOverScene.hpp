//app/scenes/GameOverScene.hpp
#pragma once
#include "app/Scene.hpp"
#include "raylib.h"

class GameOverScene : public Scene {
public:
    void update(AppContext& ctx, const std::vector<Intent>& intents) override;
    void draw(AppContext& ctx, bool onTop) override;

private:
    static Rectangle buttonRect(int index);   // 0 = NEW BATTLE, 1 = QUIT
    static int hoveredButton(Vector2 logicalMouse);
    void restart(AppContext& ctx);
};
