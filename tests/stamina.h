#pragma once
#include "Run.h"

inline void staminaChecks()
{
    World world;
    for (int direction : {2, 3}) {
        for (int offset : {0, Hz/2, Hz - 1}) {
            Run run(world, 7);
            run.enemies.clear();
            const Cell water{10,10};
            const Cell start = water - Directions[direction];
            const Cell end = water + Directions[direction];
            run.player.origin = run.player.target = start;
            run.map.at(start) = run.map.at(end) = Terrain::Snow;
            run.map.at(water) = Terrain::Water;
            for (int i = 0; i < 2 * Hz; ++i) {
                if (i == offset + Run::StepTicks) {
                    CHECK(run.terrain() == Terrain::Water);
                    const int stamina = run.player.stamina;
                    run.pause();
                    for (int j = 0; j < Hz; ++j) run.tick(direction);
                    CHECK(run.ticks == i && run.player.stamina == stamina);
                    run.pause();
                }
                run.tick(i >= offset && i < offset + 2*Run::StepTicks ? direction : -1);
            }
            CHECK(run.player.cell() == end);
            CHECK(run.player.stamina == 92); // 1.7 s on snow, 0.3 s in water
        }
    }

    Player bear({0,0});
    auto drain = [&](int ticks, Terrain terrain = Terrain::Snow) {
        for (int i = 0; i < ticks; ++i) {
            bear.advance();
            bear.drain(terrain);
        }
    };
    bear.health = 90;
    drain(Hz - 1);
    CHECK(bear.health == 90);
    drain(1);
    CHECK(bear.health == 92 && bear.stamina == 98);
    bear.hurt(5);
    drain(Hz);
    CHECK(bear.health == 87);
    bear.hurt(5);
    drain(2 * Hz - 1);
    CHECK(bear.health == 82);
    drain(1);
    CHECK(bear.health == 84);
    bear.stamina = 82;
    drain(Hz, Terrain::Ice);
    CHECK(bear.health == 84 && bear.stamina == 80);

    bear.stamina = 1;
    drain(Hz, Terrain::Water);
    CHECK(bear.stamina == 0 && bear.health == 69 && bear.hit == 0);
    drain(Hz);
    CHECK(bear.health == 67);
    drain(5 * Hz, Terrain::Water);
    CHECK(bear.health == 0);

    bear.fish = 0;
    bear.hibernate();
    drain(Hz/2 - 1);
    bear.hurt(5);
    bear.hibernate();
    bear.health = 99;
    drain(1);
    CHECK(bear.stamina == 100);
    drain(Hz - 1);
    CHECK(bear.health == 100 && bear.stamina == 98);
}
