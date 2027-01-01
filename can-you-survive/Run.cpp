#include "Run.h"
#include <algorithm>
#include <queue>
#include <stdexcept>

World::World()
{
    for (int year = 1; year <= Years; ++year) {
        winters.emplace_back(year);
        if (!winters.back().snowCount())
            throw std::runtime_error("No snow for hibernation in year " + std::to_string(year));
    }
}

Run::Run(const World& data, unsigned seed, Mode selected)
    : mode(selected), player(data.spawns.player), cub(data.spawns.player), map(data.winters.front()), world(data), random(seed)
{
    beginYear(player.cell());
}

int Run::swimCost() const
{
    return story() ? (carrying() ? 12 : 10) : (carrying() ? Player::CarryCost : Player::SwimCost);
}

bool Run::shelter(Cell p) const
{
    return map.at(p) == Terrain::Snow && (!needsDen() || p == world.spawns.player);
}

Cell Run::destination() const
{
    return story() ? guide().goal : survivalDestination();
}

Cell Run::survivalDestination() const
{
    if (familyFed() && !needsExtraFish()) return nearestSnow();
    const auto here = player.cell();
    auto cost = [here](Cell p){ return std::abs(p.x-here.x) + std::abs(p.y-here.y); };
    if (fish.empty()) return here;
    return std::min_element(fish.begin(),fish.end(),[&](Fish a, Fish b){
        return cost(a.cell) < cost(b.cell);
    })->cell;
}

Cell Run::guideStep() const
{
    return guide().first;
}

Run::Guide Run::guide() const
{
    const Cell here = player.cell();
    const bool seekShelter = familyFed() && !needsExtraFish();
    if (!seekShelter && fish.empty()) return {here, here};
    const Cell fixed = story() ? here : survivalDestination();
    auto goal = [&](Cell p) {
        if (!story()) return p == fixed;
        if (seekShelter) return shelter(p);
        return std::any_of(fish.begin(), fish.end(), [p](Fish f){ return f.cell == p; });
    };
    // Breadth first, visiting dry steps before swims at equal distance.
    bool seen[Tilemap::Side][Tilemap::Side]{};
    seen[here.x][here.y] = true;
    for (const auto& bear : enemies) {
        seen[bear.origin.x][bear.origin.y] = true;
        seen[bear.target.x][bear.target.y] = true;
    }
    std::queue<Guide> pending;
    pending.push({here, here});
    while (!pending.empty()) {
        const auto step = pending.front();
        pending.pop();
        if (goal(step.goal)) return step;
        for (bool water : {false, true}) {
            for (Cell d : Directions) {
                const Cell p = step.goal + d;
                if (!Tilemap::contains(p) || seen[p.x][p.y] || (map.at(p) == Terrain::Water) != water) continue;
                seen[p.x][p.y] = true;
                pending.push({p, step.goal == here ? p : step.first});
            }
        }
    }
    return {here, here};
}

void Run::meal(const std::string& text, Cue sound, const std::string& popup)
{
    mealNotice = text;
    mealPopup = popup;
    mealTicks = MealTime;
    notice.clear();
    cue = sound;
}

void Run::tell(const std::string& text, Cue sound)
{
    notice = text;
    noticeTime = Hz * 2;
    cue = sound;
}

Cell Run::nearestSnow(const Tilemap& grid) const
{
    Cell best{};
    int steps = 2 * Tilemap::Side;
    const auto here = player.cell();
    for (int y = 0; y < Tilemap::Side; ++y) {
        for (int x = 0; x < Tilemap::Side; ++x) {
            int cost = std::abs(here.x-x) + std::abs(here.y-y);
            if (cost < steps && grid.at({x,y}) == Terrain::Snow) {
                best = {x,y};
                steps = cost;
            }
        }
    }
    return best;
}

void Run::beginYear(Cell home)
{
    lastShelter = home;
    returns.clear();
    ticks = attackWait = eatWait = dangerWait = noticeTime = 0;
    notice.clear();
    mealNotice.clear();
    mealPopup.clear();
    mealTicks = 0;
    enemies.clear();
    fish.clear();
    player.origin = player.target = home;
    player.remaining = player.hit = 0;
    if (terrain() != Terrain::Snow) player.origin = player.target = nearestSnow();
    cub = PolarBear(player.origin);
    cub.direction = player.direction;
    cubFed = false;
    cubFedAt = -1;
    swimTicks = liftTicks = callWait = 0;
    pairedCatch = false;
    if (needsDen()) {
        // Two visible catches teach the full loop before any rivals arrive.
        for (Cell offset : {Cell{3,0}, Cell{-3,1}}) {
            Cell p = player.cell() + offset;
            if (p.x < 0 || p.x >= Tilemap::Side) p.x = player.cell().x - offset.x;
            if (p.y >= Tilemap::Side) p.y = player.cell().y - offset.y;
            map.at(p) = Terrain::Water;
            fish.push_back({p,true});
        }
        return;
    }
    for (Cell p : world.spawns.enemies) {
        if (story() && int(enemies.size()) >= chapter()) break;
        if (year == 1 && vacant(p) && map.at(p) != Terrain::Water) enemies.emplace_back(p, year);
        else spawnEnemy();
    }
}

void Run::pause()
{
    if (phase == Phase::Playing) phase = Phase::Paused;
    else if (phase == Phase::Paused || phase == Phase::Waking) phase = Phase::Playing;
}

bool Run::safeUntilDusk() const
{
    // Round up to include any fractional drain already owed. Snow costs 2/s.
    const int cost = (Player::WalkCost * std::max(0, Dusk - ticks) + Hz - 1) / Hz;
    return player.stamina + player.health > cost;
}

bool Run::canRest() const
{
    return phase == Phase::Playing && !dark() && familyFed() && !player.remaining &&
           shelter(player.cell()) && safeUntilDusk() && targetIndex() < 0;
}

bool Run::shelterWillMelt() const
{
    return year < Years && terrain() == Terrain::Snow &&
           world.winters.at(nextYear()-1).at(player.cell()) != Terrain::Snow;
}

std::string Run::winterHint() const
{
    if (!dark()) return "Night in " + std::to_string((Dusk - ticks + Hz - 1) / Hz) + "s";
    if (!familyFed()) return cubFed ? "Find your meal" : "Find two meals";
    if (!shelter(player.cell())) return needsDen() ? "Go home" : "Find white snow";
    if (player.remaining) return "Stop on white snow";
    return "Q   Hibernate";
}

void Run::hibernate()
{
    if (phase != Phase::Playing) return;
    if (!dark() || !familyFed() || player.remaining || !shelter(player.cell())) {
        if (dark()) tell(winterHint(), Cue::Blocked);
        else if (!familyFed()) tell(cubFed ? "Find one more meal" : "Find food for two", Cue::Blocked);
        else if (needsDen() && !atDen()) tell("Go to the gold house", Cue::Blocked);
        else if (player.remaining || terrain() != Terrain::Snow) tell("Rest on white snow", Cue::Blocked);
        else if (targetIndex() >= 0) tell("A rival is too close", Cue::Blocked);
        else tell("Too tired to rest safely", Cue::Blocked);
        return;
    }
    if (atDen()) ++wintersHome;
    player.hibernate();
    if (year == Years) { phase = Phase::Survived; cue = Cue::None; return; }
    cue = Cue::Winter;
    year = nextYear();
    map = world.winters.at(year-1);
    beginYear(player.cell());
    phase = Phase::Waking;
}

void Run::eat()
{
    if (!story()) eatFish(false);
}

void Run::eatFish(bool automatic)
{
    if (phase != Phase::Playing || eatWait) return;
    if (!player.fish) {
        if (!automatic) meal(player.meals ? "Already fed. No fish left." :
            cubFed ? "Your cub ate first. Catch your fish." : "Catch a fish for your cub first.", Cue::Blocked);
        return;
    }
    const int stamina = player.stamina;
    const int health = player.health;
    if (!automatic && stamina == player.maxStamina && health == player.maxHealth) {
        meal("Stamina full. Fish kept for winter.", Cue::Store);
        return;
    }
    player.eat();
    eatWait = Hz / 2;
    showGain(automatic ? "Auto-eat" : "You ate", stamina, health);
}

void Run::showGain(std::string result, int stamina, int health)
{
    if (player.stamina > stamina) result += "   +" + std::to_string(player.stamina-stamina) + " stamina";
    if (player.health > health) result += "   +" + std::to_string(player.health-health) + " health";
    const auto popup = player.stamina > stamina ? "+" + std::to_string(player.stamina-stamina) + " stamina" :
                       player.health > health ? "+" + std::to_string(player.health-health) + " health" : "Fed";
    meal(result, Cue::Eat, story() ? "You ate!" : popup);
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
    player.stamina = std::max(0, player.stamina - 2);
    bear.hurt(player.damage + std::uniform_int_distribution<int>(0,4)(random));
    cue = Cue::Hit;
    if (bear.health) return;
    const Cell drop = bear.cell();
    enemies.erase(enemies.begin() + i);
    ++player.fights;
    player.xp += 50 + 10 * year;
    if (std::none_of(fish.begin(), fish.end(), [drop](Fish f){ return f.cell == drop; }))
        fish.push_back({drop, false});
    // Give the player time to retrieve the drop without feeding an endless fight.
    returns.push_back(ticks + 12 * Hz);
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
        if (!vacant(p) || cub.occupies(p)) continue;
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

// One shoal, two possible catches. The short channel takes the cub beyond its swimming
// range. The other fish is reachable with just the last step in water.
bool Run::offerCrossing()
{
    const Cell start = player.cell();
    auto clear = [&](Cell p) {
        return vacant(p) && p != world.spawns.player &&
               std::none_of(fish.begin(),fish.end(),[p](Fish f){ return f.cell == p; });
    };
    const char* names[] = {"up","down","left","right"};
    for (int i = 0; i < 4; ++i) {
        const Cell near = Directions[i];
        auto channel = [&](int steps) { return start + near * steps; };
        if (!clear(channel(1)) || !clear(channel(2)) || !clear(channel(3))) continue;
        // Favour a horizontal walk so the farther fish is visible in widescreen.
        for (int j : {2,3,0,1}) {
            const Cell far = Directions[j];
            if (near == far) continue;
            for (int steps = 1; steps <= 6; ++steps) {
                const Cell p = start + far * steps;
                if (!clear(p)) break;
                if (steps >= 4 && map.at(p) != Terrain::Snow) {
                    for (int n = 1; n <= 3; ++n) map.at(channel(n)) = Terrain::Water;
                    map.at(p) = Terrain::Water;
                    fish.push_back({channel(3), true, true});
                    fish.push_back({p, true, true});
                    tell(std::string("Swim ") + names[i] + " or walk " + names[j], Cue::None);
                    noticeTime = 3 * Hz;
                    return true;
                }
                if (map.at(p) == Terrain::Water) break;
            }
        }
    }
    return false;
}

void Run::updateTerrain()
{
    if (needsDen()) return;
    // Melt uniformly. Also keep a fishing hole within a short walk when possible.
    if (ticks % 24 == 0) {
        auto ice = map.matching(Terrain::Ice);
        if (!ice.empty()) map.at(pick(ice)) = Terrain::Water;
    }
    const int interval = (4 + (year - 1) / 4) * Hz;
    const int first = pairedCatch ? interval : 2 * Hz;
    if (ticks < first || (ticks - first) % interval != 0) return;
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
    fish.push_back({p, true, false, ticks});
}

void Run::updateFood()
{
    const Cell here = player.cell();
    const bool scatter = pairedCatch && std::any_of(fish.begin(),fish.end(),
        [here](Fish f){ return f.shoal && f.cell == here; });
    fish.erase(std::remove_if(fish.begin(), fish.end(), [&](Fish f) {
        if (here != f.cell) return scatter && f.shoal;
        const int stamina = player.stamina, health = player.health;
        f.collect(player, !cubFed);
        if (!cubFed) {
            cubFed = true;
            cubFedAt = ticks;
            meal("Your cub ate the first meal", Cue::Catch, "Cub fed!");
        } else if (f.sea && !story()) {
            meal("+1 fish stored   /   Your meal is ready", Cue::Store, "+1 fish");
        } else {
            if (f.sea) player.eat();
            showGain(f.sea ? "You ate" : "You ate the rival's meal", stamina, health);
        }
        return true;
    }), fish.end());
}

bool Run::landing() const
{
    return player.remaining && map.at(player.origin) == Terrain::Water &&
           map.at(player.target) != Terrain::Water;
}

void Run::tick(int direction)
{
    if (phase != Phase::Playing) return;
    ++ticks;
    if (noticeTime && --noticeTime == 0) notice.clear();
    if (mealTicks && --mealTicks == 0) {
        mealNotice.clear();
        mealPopup.clear();
    }
    if (attackWait) --attackWait;
    if (eatWait) --eatWait;
    if (dangerWait) --dangerWait;
    if (callWait) --callWait;
    if (ticks == 1 && (story() ? year == 5 : year % 3 == 0)) pairedCatch = offerCrossing();
    auto follow = [&] {
        for (int d = 0; d < 4; ++d)
            if (cub.origin + Directions[d] == player.origin) cub.step(d, StepTicks);
    };
    if (direction >= 0 && direction < 4 && !player.remaining && vacant(player.origin + Directions[direction])) {
        // Follow the last completed step, including corners and reversals.
        player.step(direction, StepTicks);
        if (!callWait && terrain() != Terrain::Water && map.at(player.target) == Terrain::Water) {
            if (cue == Cue::None) cue = Cue::Cub;
            callWait = 5 * Hz;
        }
        follow();
    }
    const bool ashore = player.remaining == 1 && landing();
    player.advance();
    cub.advance();
    updateTerrain();
    if (ashore) {
        cub.origin = cub.target = player.origin;
        cub.direction = player.direction;
    }
    // Ice can also melt under the cub while the adult is still on snow.
    if (!player.remaining && !cub.remaining && terrain() != Terrain::Water &&
        map.at(cub.origin) == Terrain::Water) follow();
    updateFood();
    swimTicks = terrain() == Terrain::Water ? swimTicks + 1 : 0;
    liftTicks = std::clamp(liftTicks + (carrying() ? 1 : -1), 0, LiftTime);
    if (!story() && player.fish && player.stamina <= AutoEat) eatFish(true);
    player.drain(terrain(), swimCost());
    if (!returns.empty() && ticks >= returns.front()) {
        spawnEnemy();
        returns.erase(returns.begin());
    }
    for (auto& enemy : enemies) {
        if (!player.health) break;
        moveEnemy(enemy);
    }
    if (!player.health) phase = Phase::Lost;
    if (ticks == Twilight) cue = Cue::Twilight;
    if (ticks == Dusk) cue = Cue::Dusk;
}
