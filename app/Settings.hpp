//app/Settings.hpp
#pragma once
#include <vector>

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
