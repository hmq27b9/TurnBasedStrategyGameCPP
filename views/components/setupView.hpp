//views/components/setupView.hpp
#pragma once
#include "models/Game.hpp"
#include "controllers/deployment.hpp"
#include "controllers/keyBindings.hpp"
#include "views/components/mapView.hpp"
#include "raylib.h"

// Rows of the pre-battle config panel.
enum class SetupRow { OwnUnits = 0, EnemyUnits = 1, Deploy = 2, Quit = 3, Count = 4 };

class setupView {
public:
    // Tints both deployment zones and marks the player's start points.
    void drawZones(const Game& g, const mapView& mv,
                   const ZoneRect& playerZone, const ZoneRect& enemyZone) const;
    // Pulsing marker around the unit currently picked up (-1 = none).
    void drawHeld(const Game& g, const mapView& mv, int heldUnitId) const;

    void drawConfigPanel(const SetupConfig& cfg, int selectedRow,
                         int startPoints, int maxOwn, int maxEnemy) const;
    void drawDeployPanel(const Game& g, int heldUnitId, int viewRotation,
                         const KeyBindings& keys, int startPoints,
                         bool beginHovered, bool backHovered) const;

    static const char* rotationName(int quarterTurns);
    static Rectangle beginButtonRect();   // logical coords (1280x720 frame)
    static Rectangle backButtonRect();
};
