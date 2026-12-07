//app/App.hpp
#pragma once
#include "app/AppContext.hpp"
#include "app/SceneStack.hpp"

// Owns the shared context and the scene stack, and runs the frame loop.
// Must be constructed after InitWindow() and destroyed before CloseWindow().
class App {
public:
    explicit App(const MapData& terrainMap);

    App(const App&)            = delete;
    App& operator=(const App&) = delete;

    void run();

private:
    AppContext ctx_;
    SceneStack scenes_;
};
