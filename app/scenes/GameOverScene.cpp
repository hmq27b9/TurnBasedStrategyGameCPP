//app/scenes/GameOverScene.cpp
#include "app/scenes/GameOverScene.hpp"
#include "app/AppContext.hpp"
#include "app/SceneStack.hpp"
#include "app/scenes/SetupScene.hpp"
#include "ui/ScreenScaler.hpp"
#include "ui/widgets/Button.hpp"
#include <memory>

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
