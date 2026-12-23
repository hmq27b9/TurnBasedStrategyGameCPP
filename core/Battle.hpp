//core/Battle.hpp
#pragma once
#include "core/World.hpp"
#include "core/Rules.hpp"
#include <optional>
#include <string>
#include <vector>

struct SetupConfig {
    int ownCount   = 4;
    int enemyCount = 5;
};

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

class Battle;

namespace ai {
    // Plays every living enemy unit through Battle's public commands:
    // each moves toward the nearest player unit (ties prefer better cover),
    // then attacks an adjacent player unit if there is one.
    void runEnemyTurn(Battle& b);
}

enum class Phase { PlayerTurn, EnemyTurn, BattleOver };

struct AttackResult {
    int  dealt = 0;
    int  counter = 0;
    bool defenderDied = false;
    bool attackerDied = false;
};

// Everything that happened, in order. Nothing consumes these yet; they are
// the hook for animation / sound later.
struct Event {
    enum class Type { Moved, Attacked };
    Type type = Type::Moved;
    int unitId = -1;               // mover / attacker
    int targetId = -1;             // Attacked only
    int fromX = 0, fromY = 0;      // Moved only
    int x = 0, y = 0;              // Moved: destination
    int dealt = 0, counter = 0;    // Attacked only
    bool defenderDied = false, attackerDied = false;
};

// The rules of one battle. Knows nothing about selection, cursors or drawing:
// callers issue commands (move / attack / endTurn) and read state back.
class Battle {
public:
    explicit Battle(const MapData& data);

    // ---- state ----
    const Map& map() const { return map_; }
    const std::string& mapName() const { return mapName_; }
    const std::vector<Unit>& units() const { return units_; }
    Phase phase() const { return phase_; }
    int   turnNumber() const { return turnNumber_; }
    bool  isOver() const;

    const Unit* unit(int id) const;          // nullptr if unknown
    const Unit* unitAt(int x, int y) const;  // living unit on that tile
    bool tileOccupied(int x, int y) const { return unitAt(x, y) != nullptr; }
    int  countAlive(Side s) const;

    // ---- queries (what the HUD / AI ask) ----
    std::vector<TilePos> reachable(const Unit& u) const;
    bool enemyInRange(const Unit& u) const;   // any living foe within attackRange
    rules::AttackPreview preview(const Unit& attacker, const Unit& defender) const;

    // ---- commands ----
    // Each validates turn, side, and unit state; returns false / nullopt if refused.
    bool move(int unitId, int x, int y);
    // A unit that moves with nothing in range has its turn ended automatically.
    std::optional<AttackResult> attack(int attackerId, int targetId);
    // Resets flags, runs the enemy AI, advances the turn. Returns the events
    // logged since the previous endTurn().
    std::vector<Event> endTurn();

    // ---- deployment edits (no turn rules; used before the battle starts) ----
    bool relocate(int unitId, int x, int y);        // fails if tile occupied / off-map
    bool swapPositions(int unitA, int unitB);

private:
    Unit* find(int id);
    bool  canCommand(const Unit& u) const;

    Map map_;
    std::vector<Unit> units_;
    std::string mapId_, mapName_;
    Phase phase_      = Phase::PlayerTurn;
    int   turnNumber_ = 1;
    std::vector<Event> log_;
};
