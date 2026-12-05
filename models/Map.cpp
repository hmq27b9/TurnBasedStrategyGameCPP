//models/Map.cpp
#include "models/Map.hpp"

// Highest move cost in the game. Equal to a standard infantry moveRange (3),
// so fording a river / climbing a mountain eats a unit's whole move.
static constexpr int COST_WORST = 3;

Tile tileFor(Terrain t) {
    Tile tile;
    tile.terrain = t;
    // walkable / moveCost / attackMod / defenseMod
    // (defenseMod is damage TAKEN: below 100 = cover, above 100 = penalty)
    switch (t) {
        case Terrain::Plain:    tile.walkable = true; tile.moveCost = 1;          tile.attackMod = 100; tile.defenseMod = 100; break;
        case Terrain::Road:     tile.walkable = true; tile.moveCost = 1;          tile.attackMod = 100; tile.defenseMod =  90; break;
        case Terrain::Wood:     tile.walkable = true; tile.moveCost = 2;          tile.attackMod =  90; tile.defenseMod =  75; break;
        case Terrain::Hill:     tile.walkable = true; tile.moveCost = 2;          tile.attackMod = 120; tile.defenseMod =  90; break;
        case Terrain::Mountain: tile.walkable = true; tile.moveCost = COST_WORST; tile.attackMod = 130; tile.defenseMod =  60; break;
        case Terrain::Swamp:    tile.walkable = true; tile.moveCost = 2;          tile.attackMod =  80; tile.defenseMod = 110; break;
        // Fording a river: units fight worse (-20% damage dealt) and are
        // easier to hit (+20% damage taken).
        case Terrain::River:    tile.walkable = true; tile.moveCost = COST_WORST; tile.attackMod =  80; tile.defenseMod = 120; break;
    }
    return tile;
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
bool Map::inBounds(int x, int y) const {
    return x >= 0 && y >= 0 && x < width_ && y < height_;
}
const Tile& Map::tileAt(int x, int y) const { return tiles_[y * width_ + x]; }
Tile&       Map::tileAt(int x, int y)       { return tiles_[y * width_ + x]; }

void Map::setTerrain(int x, int y, Terrain t) {
    if (!inBounds(x, y)) return;
    tiles_[y * width_ + x] = tileFor(t);
}
