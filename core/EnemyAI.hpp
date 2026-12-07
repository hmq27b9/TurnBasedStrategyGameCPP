//core/EnemyAI.hpp
#pragma once

class Battle;

namespace ai {
    // Plays every living enemy unit through Battle's public commands:
    // each moves toward the nearest player unit (ties prefer better cover),
    // then attacks an adjacent player unit if there is one.
    void runEnemyTurn(Battle& b);
}
