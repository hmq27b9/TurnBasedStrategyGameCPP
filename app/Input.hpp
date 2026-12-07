//app/Input.hpp
#pragma once
#include "app/KeyBindings.hpp"
#include "ui/ScreenScaler.hpp"
#include <vector>

// Raw keys/mouse are turned into Intents ONCE per frame; scenes only ever
// look at intents. Two families:
//   rebindable (via KeyBindings): CursorMove, Confirm, EndTurn, NextUnit,
//                                 RotateView, Fullscreen
//   fixed (never rebindable):     Menu*, Restart, Quit
// Pointer intents carry LOGICAL (1280x720 frame) coordinates.
enum class IntentType {
    CursorMove, Confirm, EndTurn, NextUnit, RotateView, Fullscreen,
    MenuUp, MenuDown, MenuLeft, MenuRight, MenuConfirm, MenuBack, MenuDelete,
    PointerMoved, PointerClicked,
    Restart,
    Quit
};

struct Intent {
    IntentType type;
    int   dx = 0, dy = 0;    // CursorMove: screen-space step
    float px = 0, py = 0;    // Pointer*: logical coordinates
};

namespace input {
    std::vector<Intent> poll(const KeyBindings& keys, const ScreenScaler& scaler);

    // Raw key for the rebind prompt (0 if none this frame).
    int pressedKey();
}
