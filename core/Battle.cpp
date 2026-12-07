//core/Battle.cpp
#include "core/Battle.hpp"
#include "core/EnemyAI.hpp"
#include <algorithm>
#include <utility>

Battle::Battle(const MapData& d)
    : map_(d), mapId_(d.id), mapName_(d.displayName)
{
    int id = 1;
    for (const auto& s : d.units) {
        Unit u;
        u.id = id++;
        u.side = s.side;
        u.name = s.name;
        u.x = s.x; u.y = s.y;
        u.hp = u.maxHp = s.hp;
        u.attackPower = s.atk;
        u.moveRange = s.moveRange;
        u.attackRange = s.attackRange;
        units_.push_back(u);
    }
}

// ---- state ----

bool Battle::isOver() const {
    return countAlive(Side::Player) == 0 || countAlive(Side::Enemy) == 0;
}

const Unit* Battle::unit(int id) const {
    for (const auto& u : units_) if (u.id == id) return &u;
    return nullptr;
}

Unit* Battle::find(int id) {
    for (auto& u : units_) if (u.id == id) return &u;
    return nullptr;
}

const Unit* Battle::unitAt(int x, int y) const {
    for (const auto& u : units_)
        if (u.isAlive() && u.x == x && u.y == y) return &u;
    return nullptr;
}

int Battle::countAlive(Side s) const {
    int n = 0;
    for (const auto& u : units_) if (u.side == s && u.isAlive()) ++n;
    return n;
}

// ---- queries ----

std::vector<TilePos> Battle::reachable(const Unit& u) const {
    return reachableTiles(map_, units_, u);
}

bool Battle::enemyInRange(const Unit& u) const {
    for (const auto& e : units_)
        if (e.isAlive() && e.side != u.side &&
            rules::manhattan(e.x, e.y, u.x, u.y) <= u.attackRange)
            return true;
    return false;
}

rules::AttackPreview Battle::preview(const Unit& a, const Unit& d) const {
    return rules::previewAttack(map_, a, d);
}

// ---- commands ----

bool Battle::canCommand(const Unit& u) const {
    return (phase_ == Phase::PlayerTurn && u.side == Side::Player) ||
           (phase_ == Phase::EnemyTurn  && u.side == Side::Enemy);
}

bool Battle::move(int unitId, int x, int y) {
    Unit* u = find(unitId);
    if (!u || !u->isAlive() || !canCommand(*u)) return false;
    if (u->hasMoved || u->hasActed) return false;
    if (!map_.inBounds(x, y)) return false;

    auto tiles = reachable(*u);
    if (std::find(tiles.begin(), tiles.end(), TilePos{x, y}) == tiles.end()) return false;

    Event ev;
    ev.type = Event::Type::Moved;
    ev.unitId = u->id;
    ev.fromX = u->x; ev.fromY = u->y;
    ev.x = x; ev.y = y;

    u->x = x; u->y = y;
    u->hasMoved = true;
    log_.push_back(ev);

    // Moved and nothing to shoot at: nothing left to do this turn.
    if (!enemyInRange(*u)) u->hasActed = true;
    return true;
}

std::optional<AttackResult> Battle::attack(int attackerId, int targetId) {
    Unit* a = find(attackerId);
    Unit* d = find(targetId);
    if (!a || !d || !canCommand(*a)) return std::nullopt;
    if (!a->isAlive() || !d->isAlive() || a->side == d->side) return std::nullopt;
    if (a->hasActed) return std::nullopt;
    if (rules::manhattan(a->x, a->y, d->x, d->y) > a->attackRange) return std::nullopt;

    rules::AttackPreview p = rules::previewAttack(map_, *a, *d);

    AttackResult r;
    r.dealt = p.dealt;
    d->hp -= p.dealt;
    r.defenderDied = !d->isAlive();
    if (p.canCounter) {
        r.counter = p.counter;
        a->hp -= p.counter;
        r.attackerDied = !a->isAlive();
    }
    a->hasActed = true;

    Event ev;
    ev.type = Event::Type::Attacked;
    ev.unitId = a->id; ev.targetId = d->id;
    ev.dealt = r.dealt; ev.counter = r.counter;
    ev.defenderDied = r.defenderDied; ev.attackerDied = r.attackerDied;
    log_.push_back(ev);

    if (isOver()) phase_ = Phase::BattleOver;
    return r;
}

std::vector<Event> Battle::endTurn() {
    if (phase_ != Phase::PlayerTurn) return {};

    for (auto& u : units_) { u.hasMoved = false; u.hasActed = false; }

    phase_ = Phase::EnemyTurn;
    ai::runEnemyTurn(*this);

    ++turnNumber_;
    phase_ = isOver() ? Phase::BattleOver : Phase::PlayerTurn;

    std::vector<Event> out;
    out.swap(log_);
    return out;
}

// ---- deployment edits ----

bool Battle::relocate(int unitId, int x, int y) {
    Unit* u = find(unitId);
    if (!u || !map_.inBounds(x, y) || tileOccupied(x, y)) return false;
    u->x = x; u->y = y;
    return true;
}

bool Battle::swapPositions(int a, int b) {
    Unit* ua = find(a);
    Unit* ub = find(b);
    if (!ua || !ub) return false;
    std::swap(ua->x, ub->x);
    std::swap(ua->y, ub->y);
    return true;
}
