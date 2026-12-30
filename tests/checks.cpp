#include "route.h"
#include <optional>
#include <iostream>
#include <sstream>
#include <stdexcept>

#define CHECK(test) do { if (!(test)) throw std::runtime_error("Failed " #test); } while (false)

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

    Run game(world, 7);
    game.player.origin = game.player.target = {29,29};
    game.tick(1);
    game.tick(3);
    CHECK(game.player.target == Cell(29,29));
    game.tick(0);
    game.pause();
    for (int i = 0; i < 120; ++i) game.tick();
    CHECK(game.ticks == 3 && game.player.remaining == 29);
    game.pause();
    for (int i = 0; i < 29; ++i) game.tick();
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
    CHECK(duel.player.fights == 1 && duel.enemies.size() == 2);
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
        CHECK(run.year == 1 && run.ticks == 0 && run.player.fish == 3);
        for (int y = 1; y <= Years; ++y) {
            CHECK(run.terrain() == Terrain::Snow && run.year == y);
            if (y > 1) run.pause();
            run.ticks = Run::Dusk;
            run.player.fish = 0;
            run.hibernate();
            CHECK(run.phase == Phase::Playing);
            run.player.fish = 1;
            run.hibernate();
        }
        CHECK(run.phase == Phase::Survived && run.player.level < Goal);
    }
}

// Drive only real movement, eating and hibernation actions. No injected food or XP.
bool play(unsigned seed, Strategy strategy)
{
    World world;
    Run run(world, seed);
    for (int i = 0; i < Hz * 600 && run.phase != Phase::Survived; ++i) {
        if (run.phase == Phase::Waking) run.pause();
        if (run.phase == Phase::Lost) break;
        int move = nextMove(run, strategy);
        if (move == HibernateAction) run.hibernate();
        else run.tick(move);
        for (auto& bear : run.enemies) {
            CHECK(Tilemap::contains(bear.target));
            CHECK(!bear.occupies(run.player.target) && !bear.occupies(run.player.origin));
            for (auto& other : run.enemies)
                if (&other != &bear) CHECK(!other.occupies(bear.target) && !other.occupies(bear.origin));
        }
    }
    std::cout << "Seed " << seed << " year " << run.year << " fish " << run.player.caught
              << " level " << run.player.level << " health " << run.player.health << '\n';
    std::cout << "Strategy " << int(strategy) << " kills " << run.player.fights << '\n';
    if (strategy == Strategy::Fish) CHECK(run.player.fights == 0);
    CHECK(run.phase == Phase::Lost || run.phase == Phase::Survived);
    return run.phase == Phase::Survived;
}

int main() try {
    grids();
    scenarios();
    int fishingWins = 0;
    for (unsigned seed : {1, 2, 42}) {
        if (play(seed, Strategy::Fish)) ++fishingWins;
        play(seed, Strategy::Mixed);
        play(seed, Strategy::Fight);
    }
    CHECK(fishingWins >= 1);
    return 0;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
