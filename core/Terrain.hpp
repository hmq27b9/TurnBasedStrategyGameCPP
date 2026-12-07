//core/Terrain.hpp
#pragma once

enum class Terrain {
    Plain,
    Road,
    Wood,
    Hill,
    Mountain,
    Swamp,
    River
};

struct TerrainStats {
    bool walkable;
    int  moveCost;
    int  attackMod;    // % multiplier applied to damage dealt from this tile
    int  defenseMod;   // % multiplier applied to damage taken on this tile
};

TerrainStats terrainStats(Terrain t);
Terrain      terrainFromCode(char code);
