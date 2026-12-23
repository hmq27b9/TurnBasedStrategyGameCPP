//core/Battle.cpp
#include "core/Battle.hpp"
#include <algorithm>
#include <utility>
#include <vector>
#include <cstdlib>

namespace {

// Evenly spread `count` tiles along the zone's edge row (bottom row for the
// player, top row for the enemy); overflow spills into the next row inward.
std::vector<std::pair<int,int>> slots(const ZoneRect& z, bool bottomEdge, int count) {
    std::vector<std::pair<int,int>> out;
    const int L = z.width();
    if (count <= 0 || L <= 0) return out;
    const int perRow = std::min(count, L);

    for (int i = 0; i < count; ++i) {
        int row = i / perRow;
        if (row >= z.height()) break;
        int inRow = i % perRow;
        int n = std::min(perRow, count - row * perRow);
        int x = z.x0 + (int)((inRow + 0.5f) * L / n);
        int y = bottomEdge ? z.y1 - row : z.y0 + row;
        out.emplace_back(x, y);
    }
    return out;
}

} // namespace

ZoneRect deployment::playerZone(const MapData& m) {
    return { 0, m.height - DEPTH, m.width - 1, m.height - 1 };
}
ZoneRect deployment::enemyZone(const MapData& m) {
    return { 0, 0, m.width - 1, DEPTH - 1 };
}

int deployment::startPoints(const MapData& m) { return playerZone(m).tiles(); }
int deployment::maxOwn(const MapData& m)      { return std::min(MAX_OWN,   startPoints(m)); }
int deployment::maxEnemy(const MapData& m)    { return std::min(MAX_ENEMY, enemyZone(m).tiles()); }

void deployment::clampConfig(const MapData& m, SetupConfig& cfg) {
    cfg.ownCount   = std::clamp(cfg.ownCount,   MIN_UNITS, std::max(MIN_UNITS, maxOwn(m)));
    cfg.enemyCount = std::clamp(cfg.enemyCount, MIN_UNITS, std::max(MIN_UNITS, maxEnemy(m)));
}

MapData deployment::buildBattleData(const MapData& terrainMap, const SetupConfig& cfgIn) {
    SetupConfig cfg = cfgIn;
    clampConfig(terrainMap, cfg);

    MapData d = terrainMap;
    d.units.clear();

    for (auto& p : slots(playerZone(d), true, cfg.ownCount)) {
        UnitSpawn s;
        s.name = "Friendly Infantry";
        s.x = p.first; s.y = p.second;
        s.side = Side::Player;
        s.hp = 10; s.atk = 3; s.moveRange = 3; s.attackRange = 1;
        d.units.push_back(s);
    }

    for (auto& p : slots(enemyZone(d), false, cfg.enemyCount)) {
        UnitSpawn s;
        s.name = "Hostile Infantry";
        s.x = p.first; s.y = p.second;
        s.side = Side::Enemy;
        s.hp = 8; s.atk = 4; s.moveRange = 3; s.attackRange = 1;
        d.units.push_back(s);
    }
    return d;
}

namespace {

int distToNearestPlayer(const Battle& b, int x, int y) {
    int best = 9999;
    for (const auto& p : b.units())
        if (p.side == Side::Player && p.isAlive())
            best = std::min(best, std::abs(p.x - x) + std::abs(p.y - y));
    return best;
}

// Moves to the reachable tile (cost-aware, may pass through fellow enemies)
// that gets closest to the nearest player unit; ties prefer better cover.
void enemyMove(Battle& b, int id) {
    const Unit* e = b.unit(id);
    if (!e) return;

    int bestDist = distToNearestPlayer(b, e->x, e->y);
    if (bestDist >= 9999 || bestDist <= 1) return;   // nobody left / already adjacent

    int bestX = e->x, bestY = e->y;
    int bestDef = b.map().tileAt(e->x, e->y).defenseMod;

    for (const auto& p : b.reachable(*e)) {
        int d   = distToNearestPlayer(b, p.first, p.second);
        int def = b.map().tileAt(p.first, p.second).defenseMod;
        if (d < bestDist || (d == bestDist && def < bestDef)) {
            bestDist = d; bestDef = def;
            bestX = p.first; bestY = p.second;
        }
    }
    if (bestX != e->x || bestY != e->y) b.move(id, bestX, bestY);
}

void enemyAttack(Battle& b, int id) {
    static const int dx[4] = {1, -1, 0, 0};
    static const int dy[4] = {0, 0, 1, -1};
    const Unit* e = b.unit(id);
    if (!e) return;
    for (int i = 0; i < 4; ++i) {
        const Unit* victim = b.unitAt(e->x + dx[i], e->y + dy[i]);
        if (!victim || victim->side != Side::Player) continue;
        b.attack(id, victim->id);
        break;
    }
}

} // namespace

namespace ai {

void runEnemyTurn(Battle& b) {
    std::vector<int> ids;
    for (const auto& u : b.units())
        if (u.side == Side::Enemy) ids.push_back(u.id);

    for (int id : ids) {
        const Unit* e = b.unit(id);
        if (!e || !e->isAlive()) continue;
        enemyMove(b, id);
        enemyAttack(b, id);
    }
}

} // namespace ai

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
