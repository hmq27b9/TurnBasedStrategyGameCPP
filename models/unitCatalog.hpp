//models/unitCatalog.hpp
#pragma once
#include "models/MapData.hpp"

// Stat templates for every unit type. Add new unit types here.
namespace unitCatalog {
    InfantrySpawn friendlyInfantry(int x, int y);
    InfantrySpawn hostileInfantry (int x, int y);
}
