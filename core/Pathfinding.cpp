//core/Pathfinding.cpp
#include "core/Pathfinding.hpp"
#include <queue>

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
    const int sx = mover.x, sy = mover.y, moveRange = mover.moveRange;
    if (!m.inBounds(sx, sy)) return out;

    std::vector<int> cost(m.width() * m.height(), -1);
    auto idx = [&](int x, int y) { return y * m.width() + x; };

    struct Node { int cost, x, y; };
    struct Cmp { bool operator()(const Node& a, const Node& b) const {
        return a.cost > b.cost;
    }};
    std::priority_queue<Node, std::vector<Node>, Cmp> pq;

    cost[idx(sx, sy)] = 0;
    pq.push({0, sx, sy});

    const int dx[4] = { 1, -1, 0, 0 };
    const int dy[4] = { 0, 0, 1, -1 };

    while (!pq.empty()) {
        Node cur = pq.top(); pq.pop();
        if (cur.cost != cost[idx(cur.x, cur.y)]) continue;

        for (int i = 0; i < 4; ++i) {
            int nx = cur.x + dx[i], ny = cur.y + dy[i];
            if (!m.inBounds(nx, ny)) continue;
            const Tile& t = m.tileAt(nx, ny);
            if (!t.walkable) continue;
            if (blockedFor(units, mover.side, nx, ny)) continue;   // allies don't block

            int total = cur.cost + t.moveCost;
            if (total > moveRange) continue;

            int& slot = cost[idx(nx, ny)];
            if (slot != -1 && slot <= total) continue;
            slot = total;
            pq.push({total, nx, ny});
        }
    }

    for (int y = 0; y < m.height(); ++y)
        for (int x = 0; x < m.width(); ++x) {
            if (x == sx && y == sy) continue;
            int c = cost[idx(x, y)];
            if (c < 0 || c > moveRange) continue;
            if (occupied(units, x, y)) continue;   // can pass through, not stop
            out.emplace_back(x, y);
        }
    return out;
}
