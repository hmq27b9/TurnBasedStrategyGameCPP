//core/Rules.hpp
#pragma once
#include "core/Map.hpp"
#include "core/Unit.hpp"

// Pure combat maths. The HUD preview and the real attack both go through
// previewAttack(), so what you see is exactly what you get.
namespace rules {
    int manhattan(int ax, int ay, int bx, int by);

    // Damage dealt scales with the attacker's remaining HP fraction.
    int damageFrom(int attackPower, int hp, int maxHp);
    // Damage actually taken scales with the defender's remaining HP fraction.
    int damageTakenBy(int incoming, int hp, int maxHp);

    // Damage `attacker` (pretending it has attackerHp) would deal to
    // `defender` (pretending it has defenderHp), terrain included.
    int previewDamage(const Map& m,
                      const Unit& attacker, int attackerHp,
                      const Unit& defender, int defenderHp);

    struct AttackPreview {
        int  dealt = 0;
        int  defenderHpAfter = 0;
        bool defenderDies = false;
        bool canCounter = false;      // defender survives AND is in its own range
        int  counter = 0;
        int  attackerHpAfter = 0;
    };
    // Does not check range or turn state; Battle::attack does that.
    AttackPreview previewAttack(const Map& m, const Unit& attacker, const Unit& defender);
}
