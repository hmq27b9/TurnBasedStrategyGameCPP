//core/Unit.hpp
#pragma once
#include <string>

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
