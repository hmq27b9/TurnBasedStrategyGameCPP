//controllers/settingsController.hpp
#pragma once
#include "controllers/keyBindings.hpp"
#include "controllers/screenSettings.hpp"

enum class SettingsResult {
    None,
    Close,            // ESC on the main menu
    EndTurnOrBack,    // context row: End Turn in battle, Back to Setup while deploying
    Quit
};

// The settings overlay: resolution, fullscreen, view angle, key bindings.
// Owns the live settings + key bindings and persists them to settings.json.
class SettingsController {
public:
    SettingsController();   // loads settings.json (if any) and applies it

    const ScreenSettings& settings() const { return settings_; }
    const ScreenSettings& preview()  const { return preview_; }
    const KeyBindings&    keys()     const { return keys_; }

    // Menu state (read by configView).
    int  item() const               { return item_; }
    bool inResolutionSubmenu() const { return resolutionSubmenu_; }
    int  resolutionSubIndex() const { return resolutionSubIndex_; }
    bool inControlsSubmenu() const  { return controlsSubmenu_; }
    int  controlsRow() const        { return controlsRow_; }
    int  controlsSlot() const       { return controlsSlot_; }
    bool capturingKey() const       { return capturingKey_; }

    void open();         // reset menu state and preview, called when the overlay opens
    SettingsResult update();

    // Hotkeys shared by every scene: rotate view + toggle fullscreen.
    void handleViewHotkeys();
    void rotateView(int quarterTurns);
    void toggleFullscreen();

private:
    SettingsResult updateMain();
    void updateResolutionSubmenu();
    void updateControlsSubmenu();

    void apply(int presetIndex, bool fullscreen);
    void persist();

    ScreenSettings settings_;
    ScreenSettings preview_;
    KeyBindings    keys_;

    int  item_ = 0;                  // SettingsItem cast to int
    bool resolutionSubmenu_ = false;
    int  resolutionSubIndex_ = 0;
    bool controlsSubmenu_ = false;
    int  controlsRow_ = 0;           // 0..Action::Count-1 = action, Count = reset row
    int  controlsSlot_ = 0;          // 0 = primary, 1 = secondary
    bool capturingKey_ = false;      // waiting for the next key press to bind
};
