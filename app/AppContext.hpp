//app/AppContext.hpp
#pragma once
#include "app/KeyBindings.hpp"
#include "app/Settings.hpp"
#include "core/Battle.hpp"
#include "core/Deployment.hpp"
#include "core/MapData.hpp"
#include "ui/ScreenScaler.hpp"
#include "ui/Viewport.hpp"
#include <memory>

class SceneStack;

// Everything scenes share. Created after InitWindow().
struct AppContext {
    explicit AppContext(const MapData& terrainMap);

    // ---- app-wide ----
    ScreenSettings settings;
    KeyBindings    keys;
    ScreenScaler   scaler{ 1280, 720 };
    Viewport       viewport;      // map<->screen maths; rotation is a global setting
    SceneStack*    scenes = nullptr;
    bool           quit = false;

    // ---- current skirmish (shared by Setup -> Deploy -> Battle) ----
    MapData     terrain;          // terrain only
    SetupConfig setup;
    std::shared_ptr<Battle> battle;

    void rebuildBattle();         // new Battle from `setup`, armies auto-placed

    // ---- settings actions (each persists settings.json) ----
    void rotateView(int quarterTurns);
    void toggleFullscreen();
    void applyWindowSettings();   // resolution + fullscreen from `settings`
    void persistSettings();

    // Mouse position in logical (1280x720) coordinates.
    Vector2 pointer() const;
};
