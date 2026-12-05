//controllers/deployController.hpp
#pragma once
#include "models/MapData.hpp"
#include "controllers/battleSession.hpp"
#include "controllers/cursorController.hpp"
#include "controllers/settingsController.hpp"
#include "views/components/mapView.hpp"
#include "views/components/screenScaler.hpp"

enum class DeployResult { None, BeginBattle, BackToSetup, OpenSettings };

// Deployment screen: pick up a unit, then click a start point to move it
// (or another unit to swap).
class DeployController {
public:
    DeployController(const MapData& terrain, SettingsController& settings, CursorController& cursor)
        : terrain_(terrain), settings_(settings), cursor_(cursor) {}

    int  heldUnitId() const { return heldUnitId_; }
    void reset()            { heldUnitId_ = -1; }

    DeployResult update(BattleSession& session, const mapView& mv, const screenScaler& sc);

private:
    void activate(Game& g, int gx, int gy);

    const MapData& terrain_;
    SettingsController& settings_;
    CursorController&   cursor_;
    int heldUnitId_ = -1;
};
