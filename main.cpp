//main.cpp
#include "raylib.h"
#include "app/App.hpp"
#include "content/maps/mapTest0.hpp"

int main() {
    InitWindow(1024, 720, "TurnBasedStrategyGameCPP");
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);

    {
        MapData firstMission = maps::mapTest0();
        App app(firstMission);
        app.run();
    }   // destroy app (and its render texture) before CloseWindow

    CloseWindow();
    return 0;
}
