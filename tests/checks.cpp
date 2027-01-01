#include "route.h"
#include <optional>
#include <iostream>
#include <sstream>
#include <stdexcept>

#define CHECK(test) do { if (!(test)) throw std::runtime_error("Failed " #test); } while (false)

#include "stamina.h"

template<class F> void rejects(F action)
{
    try { action(); } catch (const std::exception&) { return; }
    throw std::runtime_error("Expected rejection");
}

void grids()
{
    for (int y = 1; y <= Years; ++y) CHECK(Tilemap(y).snowCount() > 0);
    std::string good;
    for (int i = 0; i < 30; ++i) good += std::string(30, '0') + "\r\n";
    std::istringstream input(good);
    Tilemap map(input, "fixture");
    CHECK(map.snowCount() == 900);
    CHECK(map.at({29,29}) == Terrain::Snow);
    for (Cell p : {Cell{30,0}, Cell{29,30}, Cell{-1,0}, Cell{0,-1}})
        rejects([&]{ map.at(p); });
    for (auto bad : {good.substr(1), good + "0", "x" + good.substr(1), good.substr(32)})
        rejects([&]{ std::istringstream data(bad); Tilemap invalid(data, "fixture"); });
    for (auto bad : {"", "02", "11", "1\n22", "1x", "1000000000000000000000000000000"})
        rejects([&]{ std::istringstream data(bad); readSpawns(data); });
    CHECK(loadSpawns().enemies.size() == 4);
    CHECK(nearestCell({63,64}) == Cell(0,1));
}


void scenarios()
{
    World world;
    CHECK(world.winters.front().snowCount() == 792);
    CHECK(world.winters.back().snowCount() == 34);
    CHECK(world.winters.back().at(world.spawns.player) == Terrain::Water);

    staminaChecks();
    Run game(world, 7);
    game.player.origin = game.player.target = {29,29};
    game.cub.origin = game.cub.target = game.player.origin;
    game.tick(1);
    game.tick(3);
    CHECK(game.player.target == Cell(29,29));
    CHECK(game.cub.target == game.player.origin && !game.cub.remaining);
    game.tick(0);
    game.pause();
    for (int i = 0; i < 120; ++i) game.tick();
    CHECK(game.ticks == 3 && game.player.remaining == Run::StepTicks - 1);
    game.pause();
    for (int i = 0; i < Run::StepTicks - 1; ++i) game.tick();
    CHECK(game.player.cell() == Cell(29,28));
    game.hibernate();
    CHECK(game.year == 1);
    game.enemies.clear();
    game.player.stamina = 0;
    game.player.health = 1;
    for (int i = 0; i < Hz; ++i) game.tick();
    CHECK(game.phase == Phase::Lost && !game.lostToRival);

    Run duel(world, 5);
    duel.enemies = {Enemy({17,3}, 1), Enemy({19,3}, 1)};
    duel.attack();
    CHECK(duel.enemies[0].health < 75 && duel.enemies[1].health == 75);
    for (int i = 0; i < Enemy::Warning - 1; ++i) duel.tick();
    CHECK(duel.player.health == 100);
    duel.tick();
    CHECK(duel.player.health == 94);
    duel.enemies[0].health = 1;
    duel.attack();
    CHECK(duel.player.fights == 1 && duel.enemies.size() == 1);
    CHECK(duel.fish.size() == 1 && !duel.fish.front().sea);
    for (int i = 0; i < 12*Hz; ++i) duel.tick();
    CHECK(duel.enemies.size() == 2);
    CHECK(duel.enemies.back().health == 75);
    CHECK(duel.map.at(duel.enemies.back().cell()) != Terrain::Water);
    CHECK(distance(duel.player.cell(), duel.enemies.back().cell()) >= 6);

    Run finalHit(world, 9);
    finalHit.enemies = {Enemy({17,3}, 1)};
    finalHit.enemies.front().windup = Enemy::Warning - 1;
    finalHit.player.health = 1;
    finalHit.player.stamina = 0;
    finalHit.tick();
    CHECK(finalHit.phase == Phase::Lost && finalHit.lostToRival);

    Player player({0,0});
    player.fish = 0;
    player.xp = 100;
    player.hibernate();
    CHECK(player.level == 2 && player.xp == 0 && player.damage == 6);

    std::optional<Run> session;
    for (int retry = 0; retry < 2; ++retry) {
        auto& run = session.emplace(world, 42);
        CHECK(run.year == 1 && run.ticks == 0 && run.player.fish == 0);
        for (int y = 1; y <= Years; ++y) {
            CHECK(run.terrain() == Terrain::Snow && run.year == y);
            CHECK(!run.cubFed && !run.player.fed() && !run.familyFed() && !run.carrying());
            CHECK(run.cub.origin == run.player.cell() && run.cub.target == run.player.cell() && !run.cub.remaining);
            if (y > 1) run.pause();
            run.ticks = Run::Dusk;
            run.hibernate();
            CHECK(run.phase == Phase::Playing);
            run.player.fish = 1;
            CHECK(!run.familyFed());
            run.hibernate();
            CHECK(run.phase == Phase::Playing && run.year == y);
            run.player.fish = 0;
            run.cubFed = true;
            run.hibernate();
            CHECK(run.phase == Phase::Playing);
            run.player.fish = 1;
            CHECK(run.familyFed());
            const auto bed = run.player.cell();
            const auto expected = run.springSnow();
            CHECK(run.shelterWillMelt() == (bed != expected));
            run.hibernate();
            if (y < Years) CHECK(run.lastShelter == bed && run.player.cell() == expected);
        }
        CHECK(run.phase == Phase::Survived && run.player.level < Goal);
    }
}

// Drive only real movement, eating and hibernation actions. No injected food or XP.
bool play(const World& world, unsigned seed, Strategy strategy, const char* name)
{
    Run run(world, seed);
    int elapsed = 0, swimming = 0, waiting = 0, drops = 0;
    for (int i = 0; i < Hz * 600 && run.phase != Phase::Survived; ++i) {
        if (run.phase == Phase::Waking) run.pause();
        if (run.phase == Phase::Lost) break;
        int move = nextMove(run, strategy);
        if (move == HibernateAction) run.hibernate();
        else {
            ++elapsed;
            if (move < 0 && !run.player.remaining && !run.dark() &&
                run.familyFed() && run.terrain() == Terrain::Snow) ++waiting;
            int meals = run.player.meals;
            run.tick(move);
            drops += run.player.meals - meals; // Stored fish are eaten in nextMove.
            if (run.terrain() == Terrain::Water) ++swimming;
        }
        for (auto& bear : run.enemies) {
            CHECK(Tilemap::contains(bear.target));
            CHECK(!bear.occupies(run.player.target) && !bear.occupies(run.player.origin));
            for (auto& other : run.enemies)
                if (&other != &bear) CHECK(!other.occupies(bear.target) && !other.occupies(bear.origin));
        }
    }
    const char* outcome = run.phase == Phase::Survived ? "survived" :
        run.phase != Phase::Lost ? "timeout" : run.lostToRival ? "rival" : "exhaustion";
    std::cout << name << " seed " << seed << " " << outcome << " year " << run.year
              << " seconds " << elapsed / double(Hz) << " swimming " << swimming / double(Hz)
              << " fed idle on snow " << waiting / double(Hz) << " fish " << run.player.caught
              << " kills " << run.player.fights << " drops eaten " << drops
              << " level " << run.player.level << " health " << run.player.health << '\n';
    if (strategy == Strategy::Fish || strategy == Strategy::Cautious) CHECK(run.player.fights == 0);
    if (strategy == Strategy::Hunter) {
        CHECK(run.player.caught == 0);
        if (run.phase == Phase::Survived) CHECK(drops >= Years);
    }
    CHECK(run.phase == Phase::Lost || run.phase == Phase::Survived);
    return run.phase == Phase::Survived;
}

void openingRoutes(const World& world)
{
    Run ordinary(world, 42);
    ordinary.enemies.clear();
    for (int i = 1; i < 2*Hz; ++i) ordinary.tick();
    CHECK(ordinary.fish.empty());
    ordinary.tick();
    CHECK(ordinary.fish.size() == 1);

    // Check both approaches with unrelated food present and verify that
    // either fish feeds the cub exactly once, even after the next spawn.
    for (int dir : {0, 3}) {
        Run run(world, 42);
        run.enemies.clear();
        run.year = 3;
        for (int y = 0; y < Tilemap::Side; ++y)
            for (int x = 0; x < Tilemap::Side; ++x) run.map.at({x,y}) = Terrain::Snow;
        Cell origin(10,10);
        run.player.origin = run.player.target = run.cub.origin = run.cub.target = origin;
        run.map.at({14,10}) = Terrain::Ice;
        run.tick();
        CHECK(run.fish.size() == 2 && run.fish[0].shoal && run.fish[1].shoal);
        CHECK(run.fish[0].cell == Cell(10,7) && run.fish[1].cell == Cell(14,10));
        CHECK(run.denOpen() && run.terrain() == Terrain::Snow);
        if (dir == 3) {
            for (int i = 1; i < 4*Hz; ++i) run.tick();
            CHECK(run.fish.size() == 3);
        }
        run.fish.push_back({{2,2},false});
        int calls = 0;
        for (int i = 0; i < (dir == 0 ? 3 : 4)*Run::StepTicks; ++i) {
            run.cue = Cue::None;
            run.tick(dir);
            if (run.cue == Cue::Cub) ++calls;
        }
        CHECK(calls == 1 && run.carrying() == (dir == 0));
        CHECK(run.cubFed && run.cubFedAt > 0 && !run.familyFed() && run.player.caught == 1);
        CHECK(run.fish.size() == (dir == 0 ? 1u : 2u));
        CHECK(!run.fish.back().sea && std::none_of(run.fish.begin(),run.fish.end(),[](Fish f){ return f.shoal; }));
    }

    Run low(world, 1);
    low.enemies.clear();
    low.cubFed = true;
    low.player.meals = 1;
    low.player.stamina = 0;
    low.player.health = 10;
    low.ticks = Run::Dusk - 5*Hz;
    CHECK(!low.canRest());
    const auto home = low.player.cell();
    const auto extra = home + Directions[3];
    low.fish.push_back({extra,true});
    CHECK(low.destination() == extra);
    low.player.fish = 1;
    CHECK(low.destination() == home);
    low.player.fish = 0;
    Run story(world, 1, Mode::Story);
    story.cubFed = true;
    story.player.meals = 1;
    story.player.stamina = 0;
    story.player.health = 10;
    CHECK(story.destination() == story.fish.front().cell);
    ++low.player.health;
    CHECK(low.canRest());
    CHECK(low.destination() == home);
    while (low.canRest()) low.tick();
    CHECK(low.dark() && low.player.health == 1);
}

void familyMeals(const World& world)
{
    Run run(world, 7);
    run.enemies.clear();
    run.player.stamina = 50;
    run.player.fish = 1;
    CHECK(!run.canRest());
    run.player.fish = 0;
    const Cell home = run.player.cell();
    const Cell water = home + Directions[3];
    run.map.at(water) = Terrain::Water;
    run.fish.push_back({water, true});
    for (int i = 0; i < Run::StepTicks; ++i) run.tick(3);
    CHECK(run.fish.empty() && run.cubFed && !run.player.fed() && !run.familyFed());
    CHECK(run.player.caught == 1 && run.player.xp == Player::FishXP);
    CHECK(run.player.meals == 0 && run.player.fish == 0 && run.player.stamina < 50);

    for (int i = 0; i < Run::StepTicks; ++i) run.tick(2);
    CHECK(run.player.cell() == home && !run.canRest());
    run.fish.push_back({water, true});
    for (int i = 0; i < Run::StepTicks; ++i) run.tick(3);
    CHECK(run.familyFed() && run.player.caught == 2 && run.player.fish == 1);
    CHECK(run.player.meals == 0 && run.player.xp == Player::FishXP);
    Run hungry = run;
    hungry.player.stamina = Run::AutoEat;
    hungry.tick();
    CHECK(hungry.player.fish == 0 && hungry.familyFed() && hungry.player.stamina > Run::AutoEat);
    CHECK(hungry.mealNotice.find("Auto-eat") == 0 && hungry.cue == Cue::Eat);
    run.eat();
    CHECK(run.player.meals == 1 && run.player.fish == 0 && run.player.xp == 2 * Player::FishXP);
    for (int i = 0; i < Run::StepTicks; ++i) run.tick(2);
    CHECK(run.canRest() && run.cub.cell() == home);
    // A thaw while waiting must not leave the cub floating behind.
    run.map.at(water) = Terrain::Snow;
    for (int i = 0; i < Run::StepTicks; ++i) run.tick(3);
    CHECK(run.cub.cell() == home);
    run.map.at(home) = Terrain::Water;
    for (int i = 0; i <= Run::StepTicks; ++i) run.tick();
    CHECK(run.cub.cell() == run.player.cell() && !run.cub.remaining);
    run.ticks = Run::Dusk;
    run.hibernate();
    CHECK(run.phase == Phase::Waking && run.year == 2 && !run.cubFed && !run.familyFed());
    CHECK(run.cubFedAt == -1);
    CHECK(run.cub.cell() == run.player.cell() && !run.cub.remaining);
}

void swimmingTurns(const World& world)
{
    Run run(world, 7);
    run.enemies.clear();
    run.map.at(run.player.cell()) = Terrain::Water;
    for (int direction : {3, 1, 2, 0}) {
        const Cell from = run.player.cell();
        const Cell behind = run.cub.cell();
        run.map.at(from + Directions[direction]) = Terrain::Water;
        for (int i = 0; i < Run::StepTicks; ++i) {
            run.tick(direction);
            CHECK(run.carrying() == (run.ticks > 2*Run::StepTicks));
            CHECK(run.cub.target == from);
            if (behind != from) {
                CHECK(run.cub.remaining == run.player.remaining);
                CHECK(run.cub.duration == run.player.duration);
                if (run.cub.remaining) CHECK(run.cub.origin == behind);
            }
            if (run.ticks == 2*Run::StepTicks || run.ticks == 2*Run::StepTicks + 1) {
                const int ticks = run.ticks, stamina = run.player.stamina;
                const auto position = run.cub.position();
                run.pause();
                for (int j = 0; j < Hz; ++j) run.tick(3);
                CHECK(run.ticks == ticks && run.player.stamina == stamina);
                CHECK(run.cub.position() == position && run.carrying() == (ticks > 2*Run::StepTicks));
                run.pause();
            }
        }
        CHECK(run.player.cell() == from + Directions[direction] && run.cub.cell() == from);
        if (run.ticks == 2*Run::StepTicks) CHECK(run.player.stamina == 91);
    }
    CHECK(run.player.stamina == 76);
    CHECK(run.carryBlend() == 1.f);
    run.map.at(run.player.cell() + Directions[3]) = Terrain::Snow;
    for (int i = 0; i < Run::StepTicks; ++i) run.tick(3);
    CHECK(!run.carrying() && run.carryBlend() == 0.f && run.cub.cell() == run.player.cell());

    for (Terrain land : {Terrain::Ice, Terrain::Snow}) {
        run.map.at(run.player.cell()) = land;
        run.tick();
        CHECK(!run.carrying());
        run.map.at(run.player.cell()) = Terrain::Water;
        for (int i = 0; i < 2*Run::StepTicks; ++i) {
            run.tick();
            CHECK(!run.carrying());
        }
        run.tick();
        CHECK(run.carrying());
    }
}

// A kill alone must not feed the hunter. Walk onto the drop even with a second rival nearby.
void droppedMeal(const World& world)
{
    Run run(world, 5);
    run.player.fish = 0;
    run.player.stamina = 50;
    Cell drop = run.player.cell() + Directions[2];
    run.enemies = {Enemy(drop, 1), Enemy(run.player.cell() + Directions[3], 1)};
    run.enemies.front().health = 1;
    run.attack();
    CHECK(run.player.fights == 1 && !run.cubFed && !run.player.fed());
    CHECK(run.fish.size() == 1 && !run.fish.front().sea && run.fish.front().cell == drop);
    const int xp = run.player.xp;
    for (int i = 0; i < Run::StepTicks; ++i) run.tick(nextMove(run, Strategy::Hunter));
    CHECK(run.player.cell() == drop && run.fish.empty());
    CHECK(run.cubFed && !run.familyFed() && run.player.xp == xp);
    CHECK(run.player.meals == 0 && run.player.stamina <= 48);
    CHECK(run.player.fish == 0 && run.player.caught == 0);
    run.fish.push_back({drop, false});
    run.tick();
    CHECK(run.familyFed() && run.player.xp == xp);
    CHECK(run.player.meals == 1 && run.player.stamina > 50);
    CHECK(run.player.fish == 0 && run.player.caught == 0);
}

void storyRoute(const World& world)
{
    Run run(world, 7, Mode::Story);
    const auto home = run.player.cell();
    auto walk = [&](int dir, int count) {
        for (int i = 0; i < count*Run::StepTicks; ++i) run.tick(dir);
    };
    CHECK(run.needsDen() && run.enemies.empty() && run.fish.size() == 2);
    CHECK(run.destination() == home + Directions[3]*3 && run.swimCost() == 10);
    run.eat();
    CHECK(run.mealNotice.empty() && run.cue == Cue::None);
    walk(3,3);
    CHECK(run.cubFed && !run.familyFed() && run.cue == Cue::Catch);
    CHECK(run.mealPopup == "Cub fed!" && run.player.fish == 0);
    Run full = run;
    full.player.stamina = full.player.maxStamina;
    full.fish.push_back({full.player.cell(), true});
    full.tick();
    CHECK(full.familyFed() && full.player.meals == 1 && full.player.fish == 0);
    CHECK(full.mealNotice == "You ate" && full.mealPopup == "You ate!" && full.cue == Cue::Eat);
    for (int i = 0; i < Hz; ++i) full.tick();
    CHECK(full.carrying() && full.swimCost() == 12);
    walk(2,6);
    walk(1,1);
    CHECK(run.familyFed() && run.player.fish == 0 && run.cue == Cue::Eat);
    CHECK(run.mealPopup == "You ate!" && run.player.meals == 1 && run.player.xp == 2 * Player::FishXP);
    CHECK(run.destination() == home);
    run.eat();
    CHECK(run.mealPopup == "You ate!" && run.cue == Cue::Eat);
    Run extra = run;
    extra.player.stamina = 10;
    extra.fish.push_back({extra.player.cell(), true});
    extra.tick();
    CHECK(extra.player.fish == 0 && extra.player.meals == 2 && extra.player.caught == 3);
    CHECK(extra.player.stamina >= 34 && extra.mealNotice.find("+25 stamina") != std::string::npos);
    CHECK(extra.player.xp == 3 * Player::FishXP && extra.cue == Cue::Eat);
    walk(0,1);
    CHECK(run.terrain() == Terrain::Snow && !run.canRest());
    run.ticks = Run::Dusk;
    run.hibernate();
    CHECK(run.phase == Phase::Playing);
    walk(3,3);
    CHECK(run.atDen() && run.player.fish == 0 && run.familyFed());
    run.hibernate();
    CHECK(run.phase == Phase::Waking && run.year == 5 && run.previousYear() == 1);
    CHECK(run.enemies.size() == 2 && run.map.at(home) == Terrain::Ice && !run.familyFed());
    CHECK(run.wintersHome == 1 && run.shelter(run.player.cell()));
    run.pause();
    run.tick();
    CHECK(run.fish.size() == 2);
    for (int year : {5,10}) {
        run.cubFed = true;
        run.player.feed(25);
        run.ticks = Run::Dusk;
        run.hibernate();
        if (year == 5) {
            CHECK(run.phase == Phase::Waking && run.year == 10 && run.previousYear() == 5);
            CHECK(run.enemies.size() == 3 && run.map.at(home) == Terrain::Water);
            run.pause();
        }
    }
    CHECK(run.phase == Phase::Survived);
}

void storyGuide(const World& world)
{
    Run run(world, 7, Mode::Story);
    run.year = Years;
    run.cubFed = true;
    run.player.feed(25);
    const Cell here{10,10};
    run.player.origin = run.player.target = here;
    for (Cell p : run.map.matching(Terrain::Snow)) run.map.at(p) = Terrain::Ice;
    run.map.at({10,9}) = run.map.at({11,11}) = Terrain::Snow;
    run.enemies.emplace_back(Cell{10,8}, Years);
    run.enemies.back().step(1, Hz);
    run.map.at({10,11}) = Terrain::Water;
    run.map.at({11,10}) = Terrain::Ice;
    CHECK(run.destination() == Cell(11,11) && run.guideStep() == Cell(11,10));
    for (Cell d : Directions) if (d.y != -1) run.enemies.emplace_back(here + d, Years);
    CHECK(run.guideStep() == here && run.destination() == here);
}

bool cautiousStory(const World& world, unsigned seed)
{
    Run run(world, seed, Mode::Story);
    for (int year : {1,5,10}) {
        CHECK(run.year == year && !run.familyFed());
        while (run.phase == Phase::Playing && run.ticks < 2 * Run::Dusk) {
            const int move = nextMove(run, Strategy::Cautious);
            if (move == HibernateAction) run.hibernate();
            else run.tick(move);
            CHECK(run.player.fish == 0);
        }
        if (run.phase != Phase::Waking && run.phase != Phase::Survived) return false;
        if (year != Years) run.pause();
    }
    return run.phase == Phase::Survived && run.wintersHome == 1 && run.player.caught >= 6;
}

int main() try {
    grids();
    scenarios();
    World world;
    storyRoute(world);
    storyGuide(world);
    bool completed = false;
    for (unsigned seed : {1, 2, 42, 7, 19}) completed |= cautiousStory(world, seed);
    CHECK(completed);
    openingRoutes(world);
    familyMeals(world);
    swimmingTurns(world);
    droppedMeal(world);
    struct Policy { Strategy strategy; const char* name; };
    const Policy policies[] = {
        {Strategy::Fish, "Fish"}, {Strategy::Mixed, "Mixed"}, {Strategy::Fight, "Fight"},
        {Strategy::Hunter, "Hunter"}, {Strategy::Cautious, "Cautious"}, {Strategy::Stationary, "Stationary"}
    };
    for (auto policy : policies) {
        int wins = 0;
        for (unsigned seed : {1, 2, 42, 7, 19})
            if (play(world, seed, policy.strategy, policy.name)) ++wins;
        if (policy.strategy == Strategy::Stationary) CHECK(wins == 0);
        else if (policy.strategy != Strategy::Fight) CHECK(wins >= 1);
    }
    return 0;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
