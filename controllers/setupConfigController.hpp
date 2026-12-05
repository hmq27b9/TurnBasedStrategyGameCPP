//controllers/setupConfigController.hpp
#pragma once
#include "models/MapData.hpp"
#include "controllers/deployment.hpp"
#include "controllers/settingsController.hpp"

enum class SetupConfigResult {
    None,
    SetupChanged,   // army sizes changed: the preview battle must be rebuilt
    GoDeploy,
    Quit,
    OpenSettings
};

// Pre-battle "choose the size of both forces" screen.
class SetupConfigController {
public:
    SetupConfigController(const MapData& terrain, SettingsController& settings)
        : terrain_(terrain), settings_(settings) { deployment::clampConfig(terrain_, cfg_); }

    const SetupConfig& config() const { return cfg_; }
    int  row() const { return row_; }
    void resetRow()  { row_ = 0; }

    SetupConfigResult update();

private:
    void adjust(int delta);

    const MapData& terrain_;
    SettingsController& settings_;
    SetupConfig cfg_;
    int row_ = 0;   // SetupRow cast to int
};
