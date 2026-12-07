//core/Pathfinding.hpp
#pragma once
#include "core/Map.hpp"
#include "core/Unit.hpp"
#include <utility>
#include <vector>

using TilePos = std::pair<int, int>;

// 4-dir Dijkstra weighted by Tile::moveCost. Tiles `mover` can END a move on.
// Opposing units block movement; same-side units can be walked through but
// not stopped on. The mover's own tile is excluded.
std::vector<TilePos> reachableTiles(const Map& map,
                                    const std::vector<Unit>& units,
                                    const Unit& mover);
