//app/Input.cpp
#include "app/Input.hpp"
#include "raylib.h"

namespace input {

std::vector<Intent> poll(const KeyBindings& keys, const ScreenScaler& scaler) {
    std::vector<Intent> out;
    auto add = [&](IntentType t, int dx = 0, int dy = 0) {
        out.push_back(Intent{ t, dx, dy, 0.0f, 0.0f });
    };

    const Vector2 v = realToVirtual(GetMousePosition(), scaler.baseWidth(), scaler.baseHeight());

    // The cursor follows the mouse only while the mouse is actually moving,
    // so keyboard navigation isn't overwritten every frame by a resting mouse.
    const Vector2 md = GetMouseDelta();
    if (md.x != 0.0f || md.y != 0.0f)
        out.push_back(Intent{ IntentType::PointerMoved, 0, 0, v.x, v.y });

    // ---- rebindable ----
    if (keys.pressed(Action::MoveLeft))   add(IntentType::CursorMove, -1,  0);
    if (keys.pressed(Action::MoveRight))  add(IntentType::CursorMove,  1,  0);
    if (keys.pressed(Action::MoveUp))     add(IntentType::CursorMove,  0, -1);
    if (keys.pressed(Action::MoveDown))   add(IntentType::CursorMove,  0,  1);
    if (keys.pressed(Action::Confirm))    add(IntentType::Confirm);
    if (keys.pressed(Action::EndTurn))    add(IntentType::EndTurn);
    if (keys.pressed(Action::NextUnit))   add(IntentType::NextUnit);
    if (keys.pressed(Action::RotateView)) add(IntentType::RotateView);
    if (keys.pressed(Action::Fullscreen)) add(IntentType::Fullscreen);

    // ---- fixed ----
    if (IsKeyPressed(KEY_UP)    || IsKeyPressed(KEY_W)) add(IntentType::MenuUp);
    if (IsKeyPressed(KEY_DOWN)  || IsKeyPressed(KEY_S)) add(IntentType::MenuDown);
    if (IsKeyPressed(KEY_LEFT)  || IsKeyPressed(KEY_A)) add(IntentType::MenuLeft);
    if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) add(IntentType::MenuRight);
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) add(IntentType::MenuConfirm);
    if (IsKeyPressed(KEY_ESCAPE)) add(IntentType::MenuBack);
    if (IsKeyPressed(KEY_BACKSPACE) || IsKeyPressed(KEY_DELETE)) add(IntentType::MenuDelete);
    if (IsKeyPressed(KEY_R)) add(IntentType::Restart);

    if ((IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL)) && IsKeyPressed(KEY_Q))
        add(IntentType::Quit);

    // Clicks last, so a click is handled after this frame's keyboard intents.
    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
        out.push_back(Intent{ IntentType::PointerClicked, 0, 0, v.x, v.y });

    return out;
}

int pressedKey() { return GetKeyPressed(); }

} // namespace input
