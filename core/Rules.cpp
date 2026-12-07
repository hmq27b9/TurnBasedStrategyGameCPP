//core/Rules.cpp
#include "core/Rules.hpp"
#include <algorithm>
#include <cstdlib>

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
