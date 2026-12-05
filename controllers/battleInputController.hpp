//controllers/battleInputController.hpp
#pragma once
#include "controllers/battleSession.hpp"
#include "controllers/cursorController.hpp"
#include "controllers/settingsController.hpp"
#include "views/components/mapView.hpp"
#include "views/components/screenScaler.hpp"

enum class BattleInputResult { None, OpenSettings };

// Translates keyboard + mouse input during a battle into cursor moves and
// calls on the battle controllers.
class BattleInputController {
public:
    BattleInputController(SettingsController& settings, CursorController& cursor,
                          const mapView& mv, const screenScaler& sc)
        : settings_(settings), cursor_(cursor), mapView_(mv), scaler_(sc) {}

    BattleInputResult update(BattleSession& session);

private:
    SettingsController& settings_;
    CursorController&   cursor_;
    const mapView&      mapView_;
    const screenScaler& scaler_;
};
