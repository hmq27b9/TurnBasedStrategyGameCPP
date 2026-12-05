//models/MapData.hpp
#pragma once
#include <string>
#include <vector>

// Plain data describing a map and the units placed on it. Map files
// (views/mapTest0/*, and future map files) produce a MapData; Game turns it into a live battlefield.
struct TerrainSpawn { int x, y; char code; };
struct InfantrySpawn {
    std::string name; int x, y; bool player;
    int hp = 10, atk = 3, moveRange = 3, attackRange = 1;
};
struct MapData {
    std::string id, displayName;
    int width = 0, height = 0;
    std::vector<TerrainSpawn>  terrain;
    std::vector<InfantrySpawn> units;
};
