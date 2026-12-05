//views/components/configView.hpp
#pragma once
#include "raylib.h"
#include "controllers/keyBindings.hpp"
#include "controllers/screenSettings.hpp"   // ResolutionPreset, ScreenSettings, SettingsItem
#include <vector>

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
