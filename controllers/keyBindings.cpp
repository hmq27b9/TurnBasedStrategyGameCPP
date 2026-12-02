//controllers/keyBindings.cpp
#include "controllers/keyBindings.hpp"
#include "raylib.h"

void KeyBindings::resetDefaults() {
    for (auto& row : keys_) for (int& k : row) k = KEY_NULL;
    auto def = [&](Action a, int p, int s) {
        keys_[(int)a][0] = p; keys_[(int)a][1] = s;
    };
    def(Action::MoveLeft,   KEY_LEFT,  KEY_A);
    def(Action::MoveRight,  KEY_RIGHT, KEY_D);
    def(Action::MoveUp,     KEY_UP,    KEY_W);
    def(Action::MoveDown,   KEY_DOWN,  KEY_S);
    def(Action::Confirm,    KEY_ENTER, KEY_SPACE);
    def(Action::EndTurn,    KEY_E,     KEY_NULL);
    def(Action::NextUnit,   KEY_TAB,   KEY_NULL);
    def(Action::RotateView, KEY_R,     KEY_NULL);
    def(Action::Fullscreen, KEY_F11,   KEY_NULL);
}

void KeyBindings::set(Action a, int slot, int key) {
    int old = keys_[(int)a][slot];
    if (key != KEY_NULL) {
        for (int i = 0; i < (int)Action::Count; ++i)
            for (int s = 0; s < SLOTS; ++s) {
                if (i == (int)a && s == slot) continue;
                if (keys_[i][s] == key) keys_[i][s] = old;   // swap
            }
    }
    keys_[(int)a][slot] = key;
}

bool KeyBindings::pressed(Action a) const {
    for (int s = 0; s < SLOTS; ++s) {
        int k = keys_[(int)a][s];
        if (k != KEY_NULL && IsKeyPressed(k)) return true;
    }
    return false;
}

const char* KeyBindings::actionLabel(Action a) {
    switch (a) {
        case Action::MoveLeft:   return "Cursor left";
        case Action::MoveRight:  return "Cursor right";
        case Action::MoveUp:     return "Cursor up";
        case Action::MoveDown:   return "Cursor down";
        case Action::Confirm:    return "Select / Act";
        case Action::EndTurn:    return "End turn";
        case Action::NextUnit:   return "Next unit";
        case Action::RotateView: return "Rotate view";
        case Action::Fullscreen: return "Toggle fullscreen";
        default: return "?";
    }
}

const char* KeyBindings::actionId(Action a) {
    switch (a) {
        case Action::MoveLeft:   return "moveLeft";
        case Action::MoveRight:  return "moveRight";
        case Action::MoveUp:     return "moveUp";
        case Action::MoveDown:   return "moveDown";
        case Action::Confirm:    return "confirm";
        case Action::EndTurn:    return "endTurn";
        case Action::NextUnit:   return "nextUnit";
        case Action::RotateView: return "rotateView";
        case Action::Fullscreen: return "toggleFullscreen";
        default: return "unknown";
    }
}

std::string KeyBindings::keyName(int k) {
    if (k == KEY_NULL) return "---";
    if (k >= KEY_A && k <= KEY_Z)       return std::string(1, (char)('A' + (k - KEY_A)));
    if (k >= KEY_ZERO && k <= KEY_NINE) return std::string(1, (char)('0' + (k - KEY_ZERO)));
    if (k >= KEY_F1 && k <= KEY_F12)    return "F" + std::to_string(k - KEY_F1 + 1);
    if (k >= KEY_KP_0 && k <= KEY_KP_9) return "Num " + std::to_string(k - KEY_KP_0);
    switch (k) {
        case KEY_SPACE:         return "Space";
        case KEY_ENTER:         return "Enter";
        case KEY_TAB:           return "Tab";
        case KEY_BACKSPACE:     return "Backspace";
        case KEY_DELETE:        return "Delete";
        case KEY_INSERT:        return "Insert";
        case KEY_HOME:          return "Home";
        case KEY_END:           return "End";
        case KEY_PAGE_UP:       return "PgUp";
        case KEY_PAGE_DOWN:     return "PgDn";
        case KEY_UP:            return "Up";
        case KEY_DOWN:          return "Down";
        case KEY_LEFT:          return "Left";
        case KEY_RIGHT:         return "Right";
        case KEY_LEFT_SHIFT:    return "L-Shift";
        case KEY_RIGHT_SHIFT:   return "R-Shift";
        case KEY_LEFT_CONTROL:  return "L-Ctrl";
        case KEY_RIGHT_CONTROL: return "R-Ctrl";
        case KEY_LEFT_ALT:      return "L-Alt";
        case KEY_RIGHT_ALT:     return "R-Alt";
        case KEY_MINUS:         return "-";
        case KEY_EQUAL:         return "=";
        case KEY_COMMA:         return ",";
        case KEY_PERIOD:        return ".";
        case KEY_SLASH:         return "/";
        case KEY_BACKSLASH:     return "\\";
        case KEY_SEMICOLON:     return ";";
        case KEY_APOSTROPHE:    return "'";
        case KEY_LEFT_BRACKET:  return "[";
        case KEY_RIGHT_BRACKET: return "]";
        case KEY_GRAVE:         return "`";
        case KEY_ESCAPE:        return "Esc";
    }
    return "Key " + std::to_string(k);
}
