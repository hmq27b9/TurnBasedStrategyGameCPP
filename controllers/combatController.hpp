//controllers/combatController.hpp
#pragma once
#include "models/Game.hpp"
#include <cstdlib>

// Combat rules: damage maths, strikes, counter-attacks, range checks.
class CombatController {
public:
    explicit CombatController(Game& g) : game_(g) {}

    // Damage dealt scales with attacker's remaining HP fraction.
    static int damageFrom(int attackPower, int hp, int maxHp);
    // Damage actually taken scales with defender's remaining HP fraction.
    static int damageTakenBy(int incoming, int hp, int maxHp);

    static int distance(int ax, int ay, int bx, int by) {
        return std::abs(ax - bx) + std::abs(ay - by);
    }

    // Single source of truth for damage (used by real strikes AND the HUD preview).
    int previewDamage(int atkPower, int atkHp, int atkMaxHp,
                      int atkX, int atkY,
                      int defHp, int defMaxHp,
                      int defX, int defY) const;

    // True if at least one living enemy is inside this unit's attack range.
    bool hasEnemyInRange(const UnitOwnInfantryLine& u) const;

    // One-sided hit.
    template <class A, class D>
    void strike(A& attacker, D& defender) {
        defender.hp -= previewDamage(attacker.attackPower, attacker.hp, attacker.maxHp,
                                     attacker.gridX, attacker.gridY,
                                     defender.hp, defender.maxHp,
                                     defender.gridX, defender.gridY);
    }

    // Attacker strikes; a surviving defender counter-strikes if the attacker
    // is inside the defender's attack range.
    template <class A, class D>
    void exchange(A& attacker, D& defender) {
        strike(attacker, defender);
        if (defender.isAlive() &&
            distance(attacker.gridX, attacker.gridY, defender.gridX, defender.gridY)
                <= defender.attackRange)
            strike(defender, attacker);
    }

private:
    Game& game_;
};
