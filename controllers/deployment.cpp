//controllers/deployment.cpp
#include "controllers/deployment.hpp"
#include <algorithm>
#include <utility>
#include <vector>

namespace {

// Evenly spread `count` tiles along the zone's edge row (bottom row for the
// player, top row for the enemy); overflow spills into the next row inward.
std::vector<std::pair<int,int>> slots(const ZoneRect& z, bool bottomEdge, int count) {
    std::vector<std::pair<int,int>> out;
    const int L = z.width();
    if (count <= 0 || L <= 0) return out;
    const int perRow = std::min(count, L);

    for (int i = 0; i < count; ++i) {
        int row = i / perRow;
        if (row >= z.height()) break;
        int inRow = i % perRow;
        int n = std::min(perRow, count - row * perRow);
        int x = z.x0 + (int)((inRow + 0.5f) * L / n);
        int y = bottomEdge ? z.y1 - row : z.y0 + row;
        out.emplace_back(x, y);
    }
    return out;
}

} // namespace

ZoneRect deployment::playerZone(const MapData& m) {
    return { 0, m.height - DEPTH, m.width - 1, m.height - 1 };
}
ZoneRect deployment::enemyZone(const MapData& m) {
    return { 0, 0, m.width - 1, DEPTH - 1 };
}

int deployment::startPoints(const MapData& m) { return playerZone(m).tiles(); }
int deployment::maxOwn(const MapData& m)      { return std::min(MAX_OWN,   startPoints(m)); }
int deployment::maxEnemy(const MapData& m)    { return std::min(MAX_ENEMY, enemyZone(m).tiles()); }

void deployment::clampConfig(const MapData& m, SetupConfig& cfg) {
    cfg.ownCount   = std::clamp(cfg.ownCount,   MIN_UNITS, std::max(MIN_UNITS, maxOwn(m)));
    cfg.enemyCount = std::clamp(cfg.enemyCount, MIN_UNITS, std::max(MIN_UNITS, maxEnemy(m)));
}

MapData deployment::buildBattleData(const MapData& terrainMap, const SetupConfig& cfgIn) {
    SetupConfig cfg = cfgIn;
    clampConfig(terrainMap, cfg);

    MapData d = terrainMap;
    d.units.clear();

    auto own = slots(playerZone(d), true, cfg.ownCount);
    for (size_t i = 0; i < own.size(); ++i) {
        InfantrySpawn s;
        s.name = "Friendly Infantry";
        s.x = own[i].first; s.y = own[i].second;
        s.player = true;
        s.hp = 10; s.atk = 3; s.moveRange = 3; s.attackRange = 1;
        d.units.push_back(s);
    }

    auto foes = slots(enemyZone(d), false, cfg.enemyCount);
    for (auto& p : foes) {
        InfantrySpawn s;
        s.name = "Hostile Infantry";
        s.x = p.first; s.y = p.second;
        s.player = false;
        s.hp = 8; s.atk = 4; s.moveRange = 3; s.attackRange = 1;
        d.units.push_back(s);
    }
    return d;
}
