//core/World.hpp
#pragma once
#include <string>
#include <vector>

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

// Extra movement for a unit that STARTS its move on this terrain.
inline int terrainMoveBonus(Terrain t) { return t == Terrain::Road ? 2 : 0; }

enum class Side { Player, Enemy };

inline Side opposite(Side s) { return s == Side::Player ? Side::Enemy : Side::Player; }

// One infantry-line unit. Replaces the old UnitOwnInfantryLine /
// UnitEnemyInfantryLine pair (they were identical).
struct Unit {
    int id = 0;
    Side side = Side::Player;
    std::string name;
    int x = 0, y = 0;
    int hp = 10, maxHp = 10;
    int moveRange = 3;
    int attackRange = 1;
    int attackPower = 3;
    bool hasMoved = false;
    bool hasActed = false;

    bool isAlive() const { return hp > 0; }
};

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
