//controllers/combatController.cpp
#include "controllers/combatController.hpp"
#include <algorithm>

int CombatController::damageFrom(int attackPower, int hp, int maxHp) {
    if (maxHp <= 0) return 0;
    int dmg = (attackPower * hp + maxHp / 2) / maxHp;
    return std::max(1, dmg);
}

int CombatController::damageTakenBy(int incoming, int hp, int maxHp) {
    if (maxHp <= 0) return 0;
    int dmg = (incoming * hp + maxHp / 2) / maxHp;
    return std::max(1, dmg);
}

int CombatController::previewDamage(int atkPower, int atkHp, int atkMaxHp,
                                    int atkX, int atkY,
                                    int defHp, int defMaxHp,
                                    int defX, int defY) const {
    const Tile& atkT = game_.map().tileAt(atkX, atkY);
    const Tile& defT = game_.map().tileAt(defX, defY);

    int raw = damageFrom(atkPower, atkHp, atkMaxHp);
    raw = raw * atkT.attackMod / 100;
    int actual = damageTakenBy(raw, defHp, defMaxHp);
    actual = actual * defT.defenseMod / 100;
    return std::max(1, actual);
}

bool CombatController::hasEnemyInRange(const UnitOwnInfantryLine& u) const {
    for (const auto& e : game_.enemyInfantry())
        if (e.isAlive() &&
            distance(e.gridX, e.gridY, u.gridX, u.gridY) <= u.attackRange)
            return true;
    return false;
}
