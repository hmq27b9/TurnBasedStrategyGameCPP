//core/Map.hpp
#pragma once
#include "core/Terrain.hpp"
#include <vector>

struct MapData;

struct Tile {
    Terrain terrain = Terrain::Plain;
    bool walkable = true;
    int  moveCost = 1;
    int  attackMod  = 100;
    int  defenseMod = 100;
};

class Map {
public:
    Map(int w, int h);
    explicit Map(const MapData& data);   // stamps terrain spawns + their stats

    int width()  const { return width_; }
    int height() const { return height_; }
    const Tile& tileAt(int x, int y) const;
    Tile&       tileAt(int x, int y);
    bool inBounds(int x, int y) const;

    // Sets the terrain and refreshes the tile's stats from terrainStats().
    void setTerrain(int x, int y, Terrain t);

private:
    int width_, height_;
    std::vector<Tile> tiles_;
};
