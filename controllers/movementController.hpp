//controllers/movementController.hpp
#pragma once
#include "models/Game.hpp"
#include <utility>
#include <vector>

// Pathing: 4-dir Dijkstra weighted by tile moveCost.
class MovementController {
public:
    explicit MovementController(Game& g) : game_(g) {}

    // Tiles `playerSide`'s unit at (sx,sy) can END a move on. Opposing units
    // block movement; same-side units can be walked through but not stopped on.
    std::vector<std::pair<int,int>> reachableFor(bool playerSide, int sx, int sy, int moveRange) const;

    // Player-side shortcuts.
    std::vector<std::pair<int,int>> reachableTiles(int sx, int sy, int moveRange) const;
    bool isReachable(int sx, int sy, int moveRange, int tx, int ty) const;

private:
    bool blockedFor(bool playerSide, int x, int y) const;

    Game& game_;
};
