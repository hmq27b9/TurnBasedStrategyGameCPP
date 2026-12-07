//ui/SetupRenderer.hpp
#pragma once
#include "core/Battle.hpp"
#include "core/Deployment.hpp"
#include "ui/Viewport.hpp"
#include "ui/widgets/Menu.hpp"
#include "raylib.h"
#include <string>

// Key names shown in the deployment help text (the scene resolves bindings).
struct DeployHints { std::string select, endTurn, rotate; };

class SetupRenderer {
public:
    // Tints both deployment zones and marks the player's start points.
    void drawZones(const Viewport& vp, const ZoneRect& playerZone, const ZoneRect& enemyZone) const;
    // Pulsing marker around the unit currently picked up (-1 = none).
    void drawHeld(const Battle& b, const Viewport& vp, int heldUnitId) const;

    void drawConfigPanel(const Menu& menu, int startPoints, int maxOwn, int maxEnemy) const;
    void drawDeployPanel(const Battle& b, int heldUnitId, int viewRotation,
                         const DeployHints& hints, int startPoints,
                         bool beginHovered, bool backHovered) const;

    static const char* rotationName(int quarterTurns);
    static Rectangle beginButtonRect();   // logical coords (1280x720 frame)
    static Rectangle backButtonRect();
};
