//controllers/settingsStore.hpp
#pragma once
#include "views/components/configView.hpp"   // ScreenSettings
#include "controllers/keyBindings.hpp"
#include <string>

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
