//app/App.cpp
#include "app/App.hpp"
#include <utility>
#include "app/Config.hpp"
#include "raylib.h"
#include "app/Scenes.hpp"
#include <memory>

void SceneStack::push(std::unique_ptr<Scene> s) {
    pending_.push_back(Op{ OpType::Push, std::move(s) });
}
void SceneStack::pop() {
    pending_.push_back(Op{ OpType::Pop, nullptr });
}
void SceneStack::replace(std::unique_ptr<Scene> s) {
    pending_.push_back(Op{ OpType::Replace, std::move(s) });
}

void SceneStack::flush() {
    // Move the queue out first: applying an op destroys scenes, and nothing
    // may queue into the vector we are iterating.
    std::vector<Op> ops;
    ops.swap(pending_);
    for (auto& op : ops) {
        switch (op.type) {
            case OpType::Push:
                stack_.push_back(std::move(op.scene));
                break;
            case OpType::Pop:
                if (!stack_.empty()) stack_.pop_back();
                break;
            case OpType::Replace:
                if (!stack_.empty()) stack_.pop_back();
                stack_.push_back(std::move(op.scene));
                break;
        }
    }
}

void SceneStack::update(AppContext& ctx, const std::vector<Intent>& intents) {
    flush();
    if (stack_.empty()) return;
    stack_.back()->update(ctx, intents);
    flush();
}

void SceneStack::draw(AppContext& ctx) {
    if (stack_.empty()) return;
    size_t first = stack_.size() - 1;
    while (first > 0 && stack_[first]->isOverlay()) --first;
    for (size_t i = first; i < stack_.size(); ++i)
        stack_[i]->draw(ctx, i + 1 == stack_.size());
}

// Area (logical coords) the map may occupy; the HUD column starts at x=840.
static constexpr int MAP_AREA_X = 30, MAP_AREA_Y = 50, MAP_AREA_W = 790, MAP_AREA_H = 640;

AppContext::AppContext(const MapData& terrainMap) : terrain(terrainMap) {
    viewport.setMap(terrain.width, terrain.height,
                    MAP_AREA_X, MAP_AREA_Y, MAP_AREA_W, MAP_AREA_H);
    deployment::clampConfig(terrain, setup);
    rebuildBattle();

    // Restore settings from the previous session (settings.json), if any.
    if (settingsStore::load(settings, keys)) {
        viewport.setRotation(settings.viewRotation);
        applyWindowSettings();
    }
}

void AppContext::rebuildBattle() {
    battle = std::make_shared<Battle>(deployment::buildBattleData(terrain, setup));
}

void AppContext::rotateView(int quarterTurns) {
    settings.viewRotation = (((settings.viewRotation + quarterTurns) % 4) + 4) % 4;
    viewport.setRotation(settings.viewRotation);
    persistSettings();
}

void AppContext::toggleFullscreen() {
    ToggleFullscreen();
    settings.fullscreen = IsWindowFullscreen();
    persistSettings();
}

void AppContext::applyWindowSettings() {
    const auto& presets = resolutionPresets();
    int presetIndex = settings.presetIndex;
    if (presetIndex < 0) presetIndex = 0;
    if (presetIndex >= (int)presets.size()) presetIndex = (int)presets.size() - 1;
    const ResolutionPreset& p = presets[presetIndex];

    if (settings.fullscreen) {
        if (IsWindowFullscreen()) ToggleFullscreen();
        SetWindowSize(p.w, p.h);
        if (!IsWindowFullscreen()) ToggleFullscreen();
    } else {
        if (IsWindowFullscreen()) ToggleFullscreen();
        SetWindowSize(p.w, p.h);
    }

    // Persist so the next playthrough starts with the same settings.
    persistSettings();
}

void AppContext::persistSettings() {
    settingsStore::save(settings, keys);
}

Vector2 AppContext::pointer() const {
    return realToVirtual(GetMousePosition(), scaler.baseWidth(), scaler.baseHeight());
}

void Cursor::ensureInBounds(const Battle& b) {
    if (b.map().inBounds(gx, gy)) return;
    for (const auto& u : b.units())
        if (u.side == Side::Player && u.isAlive()) { gx = u.x; gy = u.y; return; }
    gx = b.map().width()  / 2;
    gy = b.map().height() / 2;
}

void Cursor::move(const Viewport& vp, const Battle& b, int dsx, int dsy) {
    if (!b.map().inBounds(gx, gy)) { ensureInBounds(b); return; }
    int x = gx, y = gy;
    if (vp.stepOnScreen(x, y, dsx, dsy)) { gx = x; gy = y; }
}

bool Cursor::trackPointer(const Viewport& vp, float px, float py) {
    int x, y;
    if (!vp.tileFromPoint(px, py, x, y)) return false;
    gx = x; gy = y;
    return true;
}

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
