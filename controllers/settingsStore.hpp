#pragma once
#include "views/components/configView.hpp"   // ScreenSettings
#include <string>

// Persists ScreenSettings as a tiny JSON file next to the executable
// (working directory), e.g.  { "presetIndex": 1, "fullscreen": false }
namespace settingsStore {
    inline const char* defaultPath() { return "settings.json"; }

    // Returns true only if a file existed and was parsed. `out` is left
    // untouched on failure; values are clamped to valid ranges.
    bool load(ScreenSettings& out, const std::string& path = defaultPath());
    bool save(const ScreenSettings& s, const std::string& path = defaultPath());
}
