//core/Map.cpp
#include "core/Map.hpp"
#include "core/MapData.hpp"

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
