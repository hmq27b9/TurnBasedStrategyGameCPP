//app/AppContext.cpp
#include "app/AppContext.hpp"
#include "app/SettingsStore.hpp"
#include "raylib.h"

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
