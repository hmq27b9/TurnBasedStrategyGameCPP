//models/unitCatalog.cpp
#include "models/unitCatalog.hpp"

InfantrySpawn unitCatalog::friendlyInfantry(int x, int y) {
    InfantrySpawn s;
    s.name = "Friendly Infantry";
    s.x = x; s.y = y;
    s.player = true;
    s.hp = 10; s.atk = 3; s.moveRange = 3; s.attackRange = 1;
    return s;
}

InfantrySpawn unitCatalog::hostileInfantry(int x, int y) {
    InfantrySpawn s;
    s.name = "Hostile Infantry";
    s.x = x; s.y = y;
    s.player = false;
    s.hp = 8; s.atk = 4; s.moveRange = 3; s.attackRange = 1;
    return s;
}
