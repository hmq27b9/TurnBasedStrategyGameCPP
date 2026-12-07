//app/App.cpp
#include "app/App.hpp"
#include "app/Input.hpp"
#include "app/scenes/SetupScene.hpp"
#include "raylib.h"
#include <memory>

App::App(const MapData& terrainMap) : ctx_(terrainMap) {
    ctx_.scenes = &scenes_;
    scenes_.push(std::make_unique<SetupScene>());
    scenes_.flush();
}

void App::run() {
    while (!WindowShouldClose() && !ctx_.quit) {
        const std::vector<Intent> intents = input::poll(ctx_.keys, ctx_.scaler);

        for (const Intent& in : intents)
            if (in.type == IntentType::Quit) ctx_.quit = true;
        if (ctx_.quit) break;

        scenes_.update(ctx_, intents);

        ctx_.scaler.beginVirtual();
        scenes_.draw(ctx_);
        ctx_.scaler.endVirtual();
    }
}
