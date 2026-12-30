#include "Run.h"
#include <algorithm>
#include <stdexcept>

World::World()
{
    for (int year = 1; year <= Years; ++year) {
        winters.emplace_back(year);
        if (!winters.back().snowCount())
            throw std::runtime_error("No snow for hibernation in year " + std::to_string(year));
    }
}

Run::Run(const World& data, unsigned seed)
    : player(data.spawns.player), map(data.winters.front()), world(data), random(seed)
{
    beginYear(player.cell());
}

void Run::tell(const std::string& text, Cue sound)
{
    notice = text;
    noticeTime = Hz * 2;
    cue = sound;
}

Cell Run::nearestSnow() const
{
    Cell best{};
    int steps = 2 * Tilemap::Side;
    for (Cell p : map.matching(Terrain::Snow)) {
        const auto delta = player.cell() - p;
        int cost = std::abs(delta.x) + std::abs(delta.y);
        if (cost < steps) { best = p; steps = cost; }
    }
    return best;
}

void Run::beginYear(Cell home)
{
    ticks = attackWait = eatWait = dangerWait = noticeTime = 0;
    notice.clear();
    enemies.clear();
    fish.clear();
    player.origin = player.target = home;
    player.remaining = player.hit = 0;
    if (terrain() != Terrain::Snow) player.origin = player.target = nearestSnow();
    for (Cell p : world.spawns.enemies) {
        if (year == 1 && vacant(p) && map.at(p) != Terrain::Water) enemies.emplace_back(p, year);
        else spawnEnemy();
    }
}

void Run::pause()
{
    if (phase == Phase::Playing) phase = Phase::Paused;
    else if (phase == Phase::Paused || phase == Phase::Waking) phase = Phase::Playing;
}

std::string Run::winterHint() const
{
    if (!dark()) return "Night in " + std::to_string((Dusk - ticks + Hz - 1) / Hz) + "s";
    if (!player.fed()) return "Find food before winter";
    if (terrain() != Terrain::Snow) return "Find white snow";
    if (player.remaining) return "Stop on white snow";
    return "Q   Hibernate";
}

void Run::hibernate()
{
    if (phase != Phase::Playing) return;
    if (!dark() || !player.fed() || player.remaining || terrain() != Terrain::Snow) {
        tell(winterHint(), Cue::Blocked);
        return;
    }
    player.hibernate();
    cue = Cue::Winter;
    if (year == Years) { phase = Phase::Survived; return; }
    ++year;
    map = world.winters.at(year-1);
    beginYear(player.cell());
    phase = Phase::Waking;
}

void Run::eat()
{
    if (phase != Phase::Playing || eatWait) return;
    if (!player.eat()) { tell("No fish stored", Cue::Blocked); return; }
    eatWait = Hz / 2;
    tell("A meal for winter", Cue::Catch);
}

bool Run::vacant(Cell p) const
{
    if (!Tilemap::contains(p) || player.occupies(p)) return false;
    return std::none_of(enemies.begin(), enemies.end(), [p](const Enemy& b){ return b.occupies(p); });
}

Cell Run::pick(const std::vector<Cell>& options)
{
    return options.at(std::uniform_int_distribution<size_t>(0, options.size()-1)(random));
}

void Run::spawnEnemy()
{
    auto options = map.matching(Terrain::Ice);
    auto snow = map.matching(Terrain::Snow);
    options.insert(options.end(), snow.begin(), snow.end());
    options.erase(std::remove_if(options.begin(), options.end(), [&](Cell p) {
        return !vacant(p) || distance(p, player.cell()) < 6;
    }), options.end());
    if (!options.empty()) enemies.emplace_back(pick(options), year);
}

int Run::targetIndex() const
{
    int target = -1;
    for (int i = 0; i < int(enemies.size()); ++i)
        if (enemies[i].adjacent(player) &&
            (target < 0 || enemies[i].windup > enemies[target].windup)) target = i;
    return target;
}

void Run::attack()
{
    if (phase != Phase::Playing || attackWait) return;
    const int i = targetIndex();
    if (i < 0) { tell("No rival within one tile", Cue::Blocked); return; }
    attackWait = Hz / 2;
    Enemy& bear = enemies[i];
    bear.hurt(player.damage + std::uniform_int_distribution<int>(0,4)(random));
    cue = Cue::Hit;
    if (bear.health) return;
    const Cell drop = bear.cell();
    enemies.erase(enemies.begin() + i);
    ++player.fights;
    player.xp += 50 + 10 * year;
    if (std::none_of(fish.begin(), fish.end(), [drop](Fish f){ return f.cell == drop; }))
        fish.push_back({drop, false});
    spawnEnemy();
}

void Run::moveEnemy(Enemy& bear)
{
    bear.advance();
    if (bear.cooldown) --bear.cooldown;
    if (bear.adjacent(player)) {
        // Only one hit can land during the shared grace period, even when surrounded.
        if (!dangerWait && !bear.cooldown && ++bear.windup >= Enemy::Warning) {
            player.hurt(bear.damage);
            if (!player.health) lostToRival = true;
            dangerWait = Hz;
            bear.cooldown = Hz * 2;
            for (auto& other : enemies) other.windup = 0;
            tell("Move away from the rival", Cue::Hit);
        }
        return;
    }
    bear.windup = 0;
    if (bear.remaining || ticks % Hz) return;
    std::array<int,4> order{0,1,2,3};
    std::shuffle(order.begin(), order.end(), random);
    Cell delta = player.cell() - bear.origin;
    if (distance(player.cell(), bear.origin) <= 5) {
        const int toward = std::abs(delta.x) > std::abs(delta.y)
            ? (delta.x < 0 ? 2 : 3) : (delta.y < 0 ? 0 : 1);
        std::iter_swap(order.begin(), std::find(order.begin(), order.end(), toward));
    }
    for (int dir : order) {
        Cell p = bear.origin + Directions[dir];
        if (!vacant(p)) continue;
        // Preserve at least one escape route for a stationary player.
        if (distance(p, player.cell()) == 1) {
            int exits = 0;
            for (auto d : Directions) {
                Cell exit = player.cell() + d;
                if (exit != p && vacant(exit)) ++exits;
            }
            if (!exits) continue;
        }
        bear.step(dir, Hz);
        break;
    }
}

void Run::updateTerrain()
{
    // Melt uniformly. Also keep a fishing hole within a short walk when possible.
    if (ticks % 24 == 0) {
        auto ice = map.matching(Terrain::Ice);
        if (!ice.empty()) map.at(pick(ice)) = Terrain::Water;
    }
    if (ticks % (4 * Hz)) return;
    auto fishingSpots = [&](Terrain type) {
        auto spots = map.matching(type);
        spots.erase(std::remove_if(spots.begin(), spots.end(), [&](Cell p) {
            return !vacant(p) || distance(p, player.cell()) > 5 ||
                   std::any_of(fish.begin(), fish.end(), [p](Fish f){ return f.cell == p; });
        }), spots.end());
        return spots;
    };
    auto water = fishingSpots(Terrain::Water);
    if (water.empty()) water = fishingSpots(Terrain::Ice);
    if (water.empty()) return;
    Cell p = pick(water);
    map.at(p) = Terrain::Water;
    fish.push_back({p, true});
}

void Run::updateFood()
{
    fish.erase(std::remove_if(fish.begin(), fish.end(), [&](Fish f) {
        if (player.cell() != f.cell) return false;
        f.collect(player);
        tell(f.sea ? "Fish stored   E to eat" : "Meal eaten", Cue::Catch);
        return true;
    }), fish.end());
}

void Run::tick(int direction)
{
    if (phase != Phase::Playing) return;
    ++ticks;
    if (noticeTime && --noticeTime == 0) notice.clear();
    if (attackWait) --attackWait;
    if (eatWait) --eatWait;
    if (dangerWait) --dangerWait;
    if (direction >= 0 && direction < 4 && !player.remaining && vacant(player.origin + Directions[direction]))
        player.step(direction, Hz/2);
    player.advance();
    updateTerrain();
    updateFood();
    if (ticks % Hz == 0) player.drain(terrain());
    for (auto& enemy : enemies) {
        if (!player.health) break;
        moveEnemy(enemy);
    }
    if (!player.health) phase = Phase::Lost;
    if (ticks == Dusk) cue = Cue::Dusk;
}
