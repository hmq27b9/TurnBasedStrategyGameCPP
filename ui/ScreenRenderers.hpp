//ui/ScreenRenderers.hpp
#pragma once
#include "ui/Display.hpp"
#include "core/Battle.hpp"
#include "raylib.h"
#include <vector>
#include <string>

class HudRenderer {
public:
    void draw(const Battle& b, int selectedId) const;
    // `moveTiles` = the scene's cached reachable set for the selected unit.
    void drawHoverPreview(const Battle& b, int selectedId,
                          const std::vector<TilePos>& moveTiles,
                          int hoverGx, int hoverGy) const;
};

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

// The three settings screens. The scene fills the Menu; this only lays out.
class SettingsRenderer {
public:
    void drawMain      (const Menu& m, int baseW, int baseH) const;
    void drawResolution(const Menu& m, int baseW, int baseH) const;
    // Row == m.count()-1 is expected to be the "Reset to defaults" row.
    void drawControls  (const Menu& m, int baseW, int baseH) const;
};
