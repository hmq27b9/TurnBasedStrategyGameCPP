//controllers/movementController.cpp
#include "controllers/movementController.hpp"
#include <queue>

// Opposing units block the way; own-side units do not.
bool MovementController::blockedFor(bool playerSide, int x, int y) const {
    if (playerSide) {
        for (const auto& e : game_.enemyInfantry())
            if (e.isAlive() && e.gridX == x && e.gridY == y) return true;
    } else {
        for (const auto& u : game_.ownInfantry())
            if (u.isAlive() && u.gridX == x && u.gridY == y) return true;
    }
    return false;
}

std::vector<std::pair<int,int>>
MovementController::reachableFor(bool playerSide, int sx, int sy, int moveRange) const {
    std::vector<std::pair<int,int>> out;
    const Map& m = game_.map();
    if (!m.inBounds(sx, sy)) return out;

    std::vector<int> cost(m.width() * m.height(), -1);
    auto idx = [&](int x, int y) { return y * m.width() + x; };

    struct Node { int cost, x, y; };
    struct Cmp { bool operator()(const Node& a, const Node& b) const {
        return a.cost > b.cost;
    }};
    std::priority_queue<Node, std::vector<Node>, Cmp> pq;

    cost[idx(sx,sy)] = 0;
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
            if (blockedFor(playerSide, nx, ny)) continue;   // allies don't block

            int step  = t.moveCost;
            int total = cur.cost + step;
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
            if (game_.tileOccupied(x, y)) continue;   // can pass through, not stop
            out.emplace_back(x, y);
        }
    return out;
}

std::vector<std::pair<int,int>>
MovementController::reachableTiles(int sx, int sy, int moveRange) const {
    return reachableFor(true, sx, sy, moveRange);
}

bool MovementController::isReachable(int sx, int sy, int moveRange, int tx, int ty) const {
    if (sx == tx && sy == ty) return false;
    for (const auto& p : reachableTiles(sx, sy, moveRange))
        if (p.first == tx && p.second == ty) return true;
    return false;
}
