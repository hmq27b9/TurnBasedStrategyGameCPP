//controllers/deployment.hpp
#pragma once
#include "models/MapData.hpp"
#include <string>

struct SetupConfig {
    int ownCount   = 4;
    int enemyCount = 5;
};

// Rows of the pre-battle config panel.
enum class SetupRow { OwnUnits = 0, EnemyUnits = 1, Deploy = 2, Quit = 3, Count = 4 };

struct ZoneRect {
    int x0, y0, x1, y1;
    bool contains(int x, int y) const { return x >= x0 && x <= x1 && y >= y0 && y <= y1; }
    int  width()  const { return x1 - x0 + 1; }
    int  height() const { return y1 - y0 + 1; }
    int  tiles()  const { return width() * height(); }
};

// Deployment zones are fixed in MAP space (player: bottom rows, enemy: top
// rows). Rotating the view only changes which screen edge they appear on.
namespace deployment {
    constexpr int DEPTH     = 2;    // rows deep a deployment zone is
    constexpr int MIN_UNITS = 1;
    constexpr int MAX_OWN   = 12;
    constexpr int MAX_ENEMY = 16;

    ZoneRect playerZone(const MapData& m);
    ZoneRect enemyZone (const MapData& m);

    // Start points = tiles in a zone, so they scale with map size.
    int startPoints(const MapData& m);
    int maxOwn  (const MapData& m);
    int maxEnemy(const MapData& m);
    void clampConfig(const MapData& m, SetupConfig& cfg);

    // Copy of `terrainMap` with both armies auto-placed (evenly spread along
    // their edge). The player can then rearrange theirs on the start points.
    MapData buildBattleData(const MapData& terrainMap, const SetupConfig& cfg);
}
