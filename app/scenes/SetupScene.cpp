//app/scenes/SetupScene.cpp
#include "app/scenes/SetupScene.hpp"
#include "app/AppContext.hpp"
#include "app/SceneStack.hpp"
#include "app/scenes/DeployScene.hpp"
#include "app/scenes/SettingsScene.hpp"
#include <memory>
#include <string>

void SetupScene::buildMenu(const AppContext& ctx) {
    auto row = [&](int i, const char* label, const std::string& val, bool arrows) {
        MenuItem it;
        it.label = label;
        if (!val.empty()) it.cells.push_back(arrows ? "<  " + val + "  >" : val);
        it.valueColor = (menu_.selected == i) ? YELLOW : LIGHTGRAY;
        return it;
    };
    menu_.items = {
        row(OwnUnits,   "Your units",  std::to_string(ctx.setup.ownCount),   true),
        row(EnemyUnits, "Enemy units", std::to_string(ctx.setup.enemyCount), true),
        row(Deploy,     "Deploy >",    "", false),
        row(Quit,       "Quit Game",   "", false),
    };
}

void SetupScene::adjust(AppContext& ctx, int delta) {
    switch (menu_.selected) {
        case OwnUnits:   ctx.setup.ownCount   += delta; break;
        case EnemyUnits: ctx.setup.enemyCount += delta; break;
        default: return;
    }
    deployment::clampConfig(ctx.terrain, ctx.setup);
    ctx.rebuildBattle();
}

void SetupScene::update(AppContext& ctx, const std::vector<Intent>& intents) {
    buildMenu(ctx);

    for (const Intent& in : intents) {
        switch (in.type) {
            case IntentType::MenuUp:    menu_.move(-1); break;
            case IntentType::MenuDown:  menu_.move(+1); break;
            case IntentType::MenuLeft:  adjust(ctx, -1); break;
            case IntentType::MenuRight: adjust(ctx, +1); break;

            case IntentType::MenuConfirm:
                switch (menu_.selected) {
                    case Deploy: ctx.scenes->replace(std::make_unique<DeployScene>(ctx)); break;
                    case Quit:   ctx.quit = true; break;
                    default:     adjust(ctx, +1); break;   // ENTER cycles/increments
                }
                return;

            case IntentType::RotateView: ctx.rotateView(1); break;
            case IntentType::Fullscreen: ctx.toggleFullscreen(); break;
            case IntentType::MenuBack:
                ctx.scenes->push(std::make_unique<SettingsScene>("-", nullptr));
                break;
            default: break;
        }
    }
}

void SetupScene::draw(AppContext& ctx, bool) {
    buildMenu(ctx);
    const Battle& b = *ctx.battle;

    maps_.draw(b.map(), ctx.viewport);   // no cursor on this screen
    setup_.drawZones(ctx.viewport, deployment::playerZone(ctx.terrain),
                                   deployment::enemyZone(ctx.terrain));
    units_.draw(b, ctx.viewport, -1, {});
    setup_.drawConfigPanel(menu_, deployment::startPoints(ctx.terrain),
                           deployment::maxOwn(ctx.terrain),
                           deployment::maxEnemy(ctx.terrain));
}
