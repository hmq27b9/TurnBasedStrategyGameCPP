//controllers/setupConfigController.cpp
#include "controllers/setupConfigController.hpp"
#include "raylib.h"

void SetupConfigController::adjust(int delta) {
    switch ((SetupRow)row_) {
        case SetupRow::OwnUnits:   cfg_.ownCount   += delta; break;
        case SetupRow::EnemyUnits: cfg_.enemyCount += delta; break;
        default: return;
    }
    deployment::clampConfig(terrain_, cfg_);
}

SetupConfigResult SetupConfigController::update() {
    const int rows = (int)SetupRow::Count;
    SetupConfigResult result = SetupConfigResult::None;

    if (IsKeyPressed(KEY_UP)   || IsKeyPressed(KEY_W)) row_ = (row_ - 1 + rows) % rows;
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) row_ = (row_ + 1) % rows;

    int delta = 0;
    if (IsKeyPressed(KEY_LEFT)  || IsKeyPressed(KEY_A)) delta = -1;
    if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) delta =  1;
    if (delta) { adjust(delta); result = SetupConfigResult::SetupChanged; }

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
        switch ((SetupRow)row_) {
            case SetupRow::Deploy: return SetupConfigResult::GoDeploy;
            case SetupRow::Quit:   return SetupConfigResult::Quit;
            default:
                adjust(+1);   // ENTER cycles/increments the selected value
                return SetupConfigResult::SetupChanged;
        }
    }

    settings_.handleViewHotkeys();
    if (IsKeyPressed(KEY_ESCAPE)) return SetupConfigResult::OpenSettings;
    return result;
}
