//controllers/keyBindings.hpp
#pragma once
#include <string>

// Rebindable in-battle actions. Menu navigation (arrows/WASD/Enter/Space/Esc)
// is intentionally NOT rebindable so the player can never lock themselves out.
enum class Action {
    MoveLeft, MoveRight, MoveUp, MoveDown,
    Confirm, EndTurn, NextUnit, RotateView, Fullscreen,
    Count
};

class KeyBindings {
public:
    static constexpr int SLOTS = 2;   // primary + secondary key per action

    KeyBindings() { resetDefaults(); }
    void resetDefaults();

    int  get(Action a, int slot) const { return keys_[(int)a][slot]; }
    // Binds `key`; if another slot already uses it, the two slots swap keys.
    void set(Action a, int slot, int key);
    // Plain assignment, no conflict handling (used when loading from disk).
    void setRaw(Action a, int slot, int key) { keys_[(int)a][slot] = key; }
    void clear(Action a, int slot) { keys_[(int)a][slot] = 0; }

    bool pressed(Action a) const;   // true if any slot's key was pressed this frame

    static const char* actionLabel(Action a);   // shown in the menu
    static const char* actionId(Action a);      // key used in settings.json
    static std::string keyName(int key);

private:
    int keys_[(int)Action::Count][SLOTS];
};
