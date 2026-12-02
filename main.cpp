//main.cpp
#include "raylib.h"
#include "routes/generalRoute.hpp"
#include "views/mapTest0/mapTest0.hpp"

int main() {
    InitWindow(1024, 720, "TurnBasedStrategyGameCPP");
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);

    {
        MapData firstMission = mapTest0::makeMapData();
        generalRoute route(firstMission);

        while (!WindowShouldClose() && !route.requestQuit()) {
            route.update();
            route.draw();
        }
    }   // destroy route (and its render texture) before CloseWindow

    CloseWindow();
    return 0;
}
