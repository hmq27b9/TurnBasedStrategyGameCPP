//controllers/gameOverController.cpp
#include "controllers/gameOverController.hpp"
#include "views/components/gameOverView.hpp"
#include "raylib.h"

int GameOverController::hoveredButton(const screenScaler& sc) const {
    Vector2 mouse = realToVirtual(GetMousePosition(), sc.baseWidth(), sc.baseHeight());
    for (int i = 0; i < 2; ++i)
        if (CheckCollisionPointRec(mouse, gameOverView::buttonRect(i))) return i;
    return -1;
}

GameOverResult GameOverController::update(const screenScaler& sc) {
    if (IsKeyPressed(KEY_R))      return GameOverResult::Restart;
    if (IsKeyPressed(KEY_ESCAPE)) return GameOverResult::Quit;

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        int hovered = hoveredButton(sc);
        if (hovered == 0) return GameOverResult::Restart;
        if (hovered == 1) return GameOverResult::Quit;
    }
    return GameOverResult::None;
}
