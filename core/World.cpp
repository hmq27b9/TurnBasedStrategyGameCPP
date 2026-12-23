//core/World.cpp
#include "core/World.hpp"

namespace {
// Highest move cost in the game. Equal to a standard infantry moveRange (3),
// so fording a river / climbing a mountain eats a unit's whole move.
constexpr int COST_WORST = 3;
}

TerrainStats terrainStats(Terrain t) {
    switch (t) {
        case Terrain::Plain:    return { true,  1,          100, 100 };
        case Terrain::Road:     return { true,  1,          100,  130 };
        case Terrain::Wood:     return { true,  2,           90,  75 };
        case Terrain::Hill:     return { true,  2,          120,  90 };
        case Terrain::Mountain: return { true,  COST_WORST, 130,  60 };
        case Terrain::Swamp:    return { true,  2,           80, 90 };
        case Terrain::River:    return { true,  COST_WORST, 70, 130 };
    }
    return { true, 1, 100, 100 };
}

Terrain terrainFromCode(char code) {
    switch (code) {
        case 'R': return Terrain::Road;
        case 'W': return Terrain::Wood;
        case 'H': return Terrain::Hill;
        case '^': return Terrain::Mountain;
        case 'S': return Terrain::Swamp;
        case '~': return Terrain::River;
        default:  return Terrain::Plain;
    }
}

Map::Map(int w, int h) : width_(w), height_(h), tiles_(w * h) {}

Map::Map(const MapData& d) : Map(d.width, d.height) {
    for (const auto& t : d.terrain) {
        if (!inBounds(t.x, t.y)) continue;
        setTerrain(t.x, t.y, terrainFromCode(t.code));
    }
}

bool Map::inBounds(int x, int y) const {
    return x >= 0 && y >= 0 && x < width_ && y < height_;
}
const Tile& Map::tileAt(int x, int y) const { return tiles_[y * width_ + x]; }
Tile&       Map::tileAt(int x, int y)       { return tiles_[y * width_ + x]; }

void Map::setTerrain(int x, int y, Terrain t) {
    Tile& tile = tileAt(x, y);
    TerrainStats s = terrainStats(t);
    tile.terrain    = t;
    tile.walkable   = s.walkable;
    tile.moveCost   = s.moveCost;
    tile.attackMod  = s.attackMod;
    tile.defenseMod = s.defenseMod;
}
