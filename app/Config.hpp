//app/Config.hpp
#pragma once
#include <string>
#include <vector>
#include "ui/Display.hpp"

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

struct ResolutionPreset { int w, h; };

inline const std::vector<ResolutionPreset>& resolutionPresets() {
    static const std::vector<ResolutionPreset> presets = {
        {1024, 720},
        {1280, 720},
        {1280, 800},
        {1366, 768},
        {1600, 900},
        {1920, 1080},
    };
    return presets;
}

struct ScreenSettings {
    int  presetIndex = 0;
    bool fullscreen  = false;
    int  viewRotation = 0;   // map view angle, quarter turns clockwise (0..3)
};

// Persists screen settings AND key bindings as a small JSON file in the
// working directory, e.g.
//   { "presetIndex": 1, "fullscreen": false,
//     "keys": { "moveLeft": [263, 65], ... } }
namespace settingsStore {
    inline const char* defaultPath() { return "settings.json"; }

    // Returns true only if a file existed and had something usable. Anything
    // missing/invalid in the file keeps the value already in `s` / `keys`.
    bool load(ScreenSettings& s, KeyBindings& keys,
              const std::string& path = defaultPath());
    bool save(const ScreenSettings& s, const KeyBindings& keys,
              const std::string& path = defaultPath());
}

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
