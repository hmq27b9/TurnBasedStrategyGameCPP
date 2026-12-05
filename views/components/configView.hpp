//views/components/configView.hpp
#pragma once
#include "raylib.h"
#include "controllers/keyBindings.hpp"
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

// Main settings menu rows.
enum class SettingsItem {
    Resolution = 0,
    Fullscreen = 1,
    ViewAngle  = 2,
    Controls   = 3,
    EndTurn    = 4,
    Quit       = 5,
    Count      = 6
};

class configView {
public:
    void draw(int selectedItem,
              int previewIndex, bool previewFullscreen, int previewRotation,
              const char* actionLabel,   // row 4: End Turn / Back to Setup
              int baseW, int baseH) const;

    void drawResolutionSubmenu(int subIndex,
                               int previewIndex, bool previewFullscreen,
                               int baseW, int baseH) const;

    // Key-binding editor. row == Action::Count is the "Reset to defaults" row.
    void drawControlsSubmenu(const KeyBindings& kb, int row, int slot,
                             bool capturing, int baseW, int baseH) const;
};
