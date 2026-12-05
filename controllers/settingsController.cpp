//controllers/settingsController.cpp
#include "controllers/settingsController.hpp"
#include "controllers/settingsStore.hpp"
#include "raylib.h"

SettingsController::SettingsController() {
    // Restore settings from the previous session (settings.json), if any.
    if (settingsStore::load(settings_, keys_)) {
        preview_ = settings_;
        apply(settings_.presetIndex, settings_.fullscreen);
    }
}

void SettingsController::open() {
    preview_ = settings_;
    item_ = 0;
    resolutionSubmenu_  = false;
    resolutionSubIndex_ = 0;
    controlsSubmenu_    = false;
    capturingKey_       = false;
}

SettingsResult SettingsController::update() {
    if (controlsSubmenu_)        { updateControlsSubmenu();   return SettingsResult::None; }
    if (resolutionSubmenu_)      { updateResolutionSubmenu(); return SettingsResult::None; }
    return updateMain();
}

// -------- shared hotkeys --------

void SettingsController::handleViewHotkeys() {
    if (keys_.pressed(Action::RotateView)) rotateView(1);
    if (keys_.pressed(Action::Fullscreen)) toggleFullscreen();
}

void SettingsController::rotateView(int quarterTurns) {
    settings_.viewRotation = (((settings_.viewRotation + quarterTurns) % 4) + 4) % 4;
    preview_.viewRotation = settings_.viewRotation;
    persist();
}

void SettingsController::toggleFullscreen() {
    ToggleFullscreen();
    settings_.fullscreen = IsWindowFullscreen();
    preview_.fullscreen  = settings_.fullscreen;
    persist();
}

// -------- main menu --------

SettingsResult SettingsController::updateMain() {
    const int itemCount = (int)SettingsItem::Count;

    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W))
        item_ = (item_ - 1 + itemCount) % itemCount;
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S))
        item_ = (item_ + 1) % itemCount;

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
        switch ((SettingsItem)item_) {
            case SettingsItem::Resolution:
                resolutionSubmenu_  = true;
                resolutionSubIndex_ = 0;
                break;
            case SettingsItem::Fullscreen:
                // Toggle only here: no left/right path, so the value can't
                // flip twice in one frame.
                preview_.fullscreen = !preview_.fullscreen;
                settings_.fullscreen = preview_.fullscreen;
                apply(settings_.presetIndex, settings_.fullscreen);
                break;
            case SettingsItem::ViewAngle:
                rotateView(1);   // global setting: saved, applies to every map
                break;
            case SettingsItem::Controls:
                controlsSubmenu_ = true;
                controlsRow_     = 0;
                controlsSlot_    = 0;
                capturingKey_    = false;
                break;
            case SettingsItem::EndTurn:
                return SettingsResult::EndTurnOrBack;
            case SettingsItem::Quit:
                return SettingsResult::Quit;
            default: break;
        }
        return SettingsResult::None;
    }

    if (IsKeyPressed(KEY_ESCAPE)) {
        preview_ = settings_;
        return SettingsResult::Close;
    }
    return SettingsResult::None;
}

// -------- resolution submenu --------

void SettingsController::updateResolutionSubmenu() {
    const int n = (int)resolutionPresets().size();

    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W))
        resolutionSubIndex_ = (resolutionSubIndex_ - 1 + n) % n;
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S))
        resolutionSubIndex_ = (resolutionSubIndex_ + 1) % n;

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
        preview_.presetIndex = resolutionSubIndex_;
        settings_ = preview_;
        apply(settings_.presetIndex, settings_.fullscreen);
        resolutionSubmenu_ = false;
    }

    if (IsKeyPressed(KEY_ESCAPE)) resolutionSubmenu_ = false;
}

// -------- controls submenu --------

void SettingsController::updateControlsSubmenu() {
    const int n    = (int)Action::Count;
    const int rows = n + 1;   // + "Reset to defaults"

    // Waiting for the new key. ESC cancels; anything else is bound.
    if (capturingKey_) {
        if (IsKeyPressed(KEY_ESCAPE)) { capturingKey_ = false; return; }
        int k = GetKeyPressed();
        if (k != 0) {
            keys_.set((Action)controlsRow_, controlsSlot_, k);
            capturingKey_ = false;
            persist();
        }
        return;
    }

    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W))
        controlsRow_ = (controlsRow_ - 1 + rows) % rows;
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S))
        controlsRow_ = (controlsRow_ + 1) % rows;
    if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A) ||
        IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D))
        controlsSlot_ = (controlsSlot_ + 1) % KeyBindings::SLOTS;

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
        if (controlsRow_ == n) {
            keys_.resetDefaults();
            persist();
        } else {
            capturingKey_ = true;
        }
        return;
    }

    if ((IsKeyPressed(KEY_BACKSPACE) || IsKeyPressed(KEY_DELETE)) && controlsRow_ < n) {
        keys_.clear((Action)controlsRow_, controlsSlot_);
        persist();
    }

    if (IsKeyPressed(KEY_ESCAPE)) controlsSubmenu_ = false;
}

// -------- apply / persist --------

void SettingsController::persist() {
    settingsStore::save(settings_, keys_);
}

void SettingsController::apply(int presetIndex, bool fullscreen) {
    const auto& presets = resolutionPresets();
    if (presetIndex < 0) presetIndex = 0;
    if (presetIndex >= (int)presets.size()) presetIndex = (int)presets.size() - 1;
    const ResolutionPreset& p = presets[presetIndex];

    if (fullscreen) {
        if (IsWindowFullscreen()) ToggleFullscreen();
        SetWindowSize(p.w, p.h);
        if (!IsWindowFullscreen()) ToggleFullscreen();
    } else {
        if (IsWindowFullscreen()) ToggleFullscreen();
        SetWindowSize(p.w, p.h);
    }

    // Persist so the next playthrough starts with the same settings.
    persist();
}
