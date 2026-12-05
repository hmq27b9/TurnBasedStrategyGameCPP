//main.cpp
#include "raylib.h"
#include "routes/sceneRouter.hpp"
#include "views/mapTest0/mapTest0.hpp"

int main() {
    InitWindow(1024, 720, "TurnBasedStrategyGameCPP");
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);

    {
        MapData firstMission = mapTest0::makeMapData();
        sceneRouter router(firstMission);

        while (!WindowShouldClose() && !router.requestQuit()) {
            router.update();
            router.draw();
        }
    }   // destroy router (and its render texture) before CloseWindow

    CloseWindow();
    return 0;
}
