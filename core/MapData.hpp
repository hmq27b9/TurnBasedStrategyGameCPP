//core/MapData.hpp
#pragma once
#include "core/Unit.hpp"
#include <string>
#include <vector>

struct TerrainSpawn { int x, y; char code; };

struct UnitSpawn {
    std::string name;
    int x = 0, y = 0;
    Side side = Side::Player;
    int hp = 10, atk = 3, moveRange = 3, attackRange = 1;
};

struct MapData {
    std::string id, displayName;
    int width = 0, height = 0;
    std::vector<TerrainSpawn> terrain;
    std::vector<UnitSpawn>    units;
};
