//app/Config.cpp
#include "app/Config.hpp"
#include "raylib.h"
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <sstream>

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

static bool findValueStart(const std::string& s, const std::string& key, size_t& pos) {
    size_t k = s.find("\"" + key + "\"");
    if (k == std::string::npos) return false;
    size_t c = s.find(':', k);
    if (c == std::string::npos) return false;
    pos = c + 1;
    while (pos < s.size() && std::isspace((unsigned char)s[pos])) ++pos;
    return pos < s.size();
}

static bool readInt(const std::string& s, const std::string& key, int& out) {
    size_t p;
    if (!findValueStart(s, key, p)) return false;
    char* end = nullptr;
    long v = std::strtol(s.c_str() + p, &end, 10);
    if (end == s.c_str() + p) return false;
    out = (int)v;
    return true;
}

static bool readBool(const std::string& s, const std::string& key, bool& out) {
    size_t p;
    if (!findValueStart(s, key, p)) return false;
    if (s.compare(p, 4, "true") == 0)  { out = true;  return true; }
    if (s.compare(p, 5, "false") == 0) { out = false; return true; }
    return false;
}

// Reads  "id": [a, b]
static bool readIntPair(const std::string& s, const std::string& key, int& a, int& b) {
    size_t p;
    if (!findValueStart(s, key, p) || s[p] != '[') return false;
    const char* c = s.c_str() + p + 1;
    char* end = nullptr;
    long va = std::strtol(c, &end, 10);
    if (end == c) return false;
    c = end;
    while (*c && (std::isspace((unsigned char)*c) || *c == ',')) ++c;
    long vb = std::strtol(c, &end, 10);
    if (end == c) return false;
    a = (int)va; b = (int)vb;
    return true;
}

bool settingsStore::load(ScreenSettings& out, KeyBindings& keys, const std::string& path) {
    std::ifstream f(path);
    if (!f) return false;
    std::stringstream ss; ss << f.rdbuf();
    const std::string text = ss.str();

    bool any = false;

    ScreenSettings tmp = out;
    int idx = tmp.presetIndex;
    if (readInt(text, "presetIndex", idx)) any = true;
    if (readBool(text, "fullscreen", tmp.fullscreen)) any = true;
    int rot = tmp.viewRotation;
    if (readInt(text, "viewRotation", rot)) { any = true; tmp.viewRotation = ((rot % 4) + 4) % 4; }
    int n = (int)resolutionPresets().size();
    tmp.presetIndex = std::clamp(idx, 0, n - 1);
    out = tmp;

    for (int i = 0; i < (int)Action::Count; ++i) {
        int a, b;
        if (!readIntPair(text, KeyBindings::actionId((Action)i), a, b)) continue;
        if (a < 0 || a > 400 || b < 0 || b > 400) continue;   // reject garbage
        keys.setRaw((Action)i, 0, a);
        keys.setRaw((Action)i, 1, b);
        any = true;
    }
    return any;
}

bool settingsStore::save(const ScreenSettings& s, const KeyBindings& keys,
                         const std::string& path) {
    std::ofstream f(path, std::ios::trunc);
    if (!f) return false;
    const auto& presets = resolutionPresets();
    int idx = std::clamp(s.presetIndex, 0, (int)presets.size() - 1);
    f << "{\n"
      << "  \"presetIndex\": " << idx << ",\n"
      << "  \"resolution\": \"" << presets[idx].w << "x" << presets[idx].h << "\",\n"
      << "  \"fullscreen\": " << (s.fullscreen ? "true" : "false") << ",\n"
      << "  \"viewRotation\": " << (((s.viewRotation % 4) + 4) % 4) << ",\n"
      << "  \"keys\": {\n";
    for (int i = 0; i < (int)Action::Count; ++i) {
        f << "    \"" << KeyBindings::actionId((Action)i) << "\": ["
          << keys.get((Action)i, 0) << ", " << keys.get((Action)i, 1) << "]"
          << (i + 1 < (int)Action::Count ? "," : "") << "\n";
    }
    f << "  }\n}\n";
    return (bool)f;
}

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
