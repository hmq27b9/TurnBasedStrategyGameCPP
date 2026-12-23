//core/Rules.cpp
#include "core/Rules.hpp"
#include <algorithm>
#include <cstdlib>
#include <queue>

namespace rules {

int manhattan(int ax, int ay, int bx, int by) {
    return std::abs(ax - bx) + std::abs(ay - by);
}

int damageFrom(int attackPower, int hp, int maxHp) {
    if (maxHp <= 0) return 0;
    int dmg = (attackPower * hp + maxHp / 2) / maxHp;
    return std::max(1, dmg);
}

int damageTakenBy(int incoming, int hp, int maxHp) {
    if (maxHp <= 0) return 0;
    int dmg = (incoming * hp + maxHp / 2) / maxHp;
    return std::max(1, dmg);
}

int previewDamage(const Map& m,
                  const Unit& attacker, int attackerHp,
                  const Unit& defender, int defenderHp) {
    const Tile& atkT = m.tileAt(attacker.x, attacker.y);
    const Tile& defT = m.tileAt(defender.x, defender.y);

    int raw = damageFrom(attacker.attackPower, attackerHp, attacker.maxHp);
    raw = raw * atkT.attackMod / 100;
    int actual = damageTakenBy(raw, defenderHp, defender.maxHp);
    actual = actual * defT.defenseMod / 100;
    return std::max(1, actual);
}

AttackPreview previewAttack(const Map& m, const Unit& atk, const Unit& def) {
    AttackPreview p;
    p.dealt           = previewDamage(m, atk, atk.hp, def, def.hp);
    p.defenderHpAfter = std::max(0, def.hp - p.dealt);
    p.defenderDies    = p.defenderHpAfter <= 0;
    p.attackerHpAfter = atk.hp;

    if (!p.defenderDies &&
        manhattan(atk.x, atk.y, def.x, def.y) <= def.attackRange) {
        p.canCounter      = true;
        p.counter         = previewDamage(m, def, p.defenderHpAfter, atk, atk.hp);
        p.attackerHpAfter = std::max(0, atk.hp - p.counter);
    }
    return p;
}

} // namespace rules

namespace {

bool blockedFor(const std::vector<Unit>& units, Side side, int x, int y) {
    for (const auto& u : units)
        if (u.isAlive() && u.side != side && u.x == x && u.y == y) return true;
    return false;
}

bool occupied(const std::vector<Unit>& units, int x, int y) {
    for (const auto& u : units)
        if (u.isAlive() && u.x == x && u.y == y) return true;
    return false;
}

} // namespace

std::vector<TilePos> reachableTiles(const Map& m,
                                    const std::vector<Unit>& units,
                                    const Unit& mover) {
    std::vector<TilePos> out;
    const int sx = mover.x, sy = mover.y;
    if (!m.inBounds(sx, sy)) return out;

    // Each tile has two states: path has not / has touched a road.
    std::vector<int> cost(m.width() * m.height() * 2, -1);
    auto idx = [&](int x, int y, int road) { return (y * m.width() + x) * 2 + road; };

    struct Node { int cost, x, y, road; };
    struct Cmp { bool operator()(const Node& a, const Node& b) const {
        return a.cost > b.cost;
    }};
    std::priority_queue<Node, std::vector<Node>, Cmp> pq;

    const int startRoad = terrainMoveBonus(m.tileAt(sx, sy).terrain) > 0;
    cost[idx(sx, sy, startRoad)] = 0;
    pq.push({0, sx, sy, startRoad});

    const int dx[4] = { 1, -1, 0, 0 };
    const int dy[4] = { 0, 0, 1, -1 };

    while (!pq.empty()) {
        Node cur = pq.top(); pq.pop();
        if (cur.cost != cost[idx(cur.x, cur.y, cur.road)]) continue;
        const int range = mover.moveRange + (cur.road ? terrainMoveBonus(Terrain::Road) : 0);

        for (int i = 0; i < 4; ++i) {
            int nx = cur.x + dx[i], ny = cur.y + dy[i];
            if (!m.inBounds(nx, ny)) continue;
            const Tile& t = m.tileAt(nx, ny);
            if (!t.walkable) continue;
            if (blockedFor(units, mover.side, nx, ny)) continue;   // allies don't block

            int total = cur.cost + t.moveCost;
            if (total > range) continue;   // a road must be reached before it helps

            const int road = cur.road || terrainMoveBonus(t.terrain) > 0;
            int& slot = cost[idx(nx, ny, road)];
            if (slot != -1 && slot <= total) continue;
            slot = total;
            pq.push({total, nx, ny, road});
        }
    }

    for (int y = 0; y < m.height(); ++y)
        for (int x = 0; x < m.width(); ++x) {
            if (x == sx && y == sy) continue;
            if (cost[idx(x, y, 0)] < 0 && cost[idx(x, y, 1)] < 0) continue;
            if (occupied(units, x, y)) continue;   // can pass through, not stop
            out.emplace_back(x, y);
        }
    return out;
}
