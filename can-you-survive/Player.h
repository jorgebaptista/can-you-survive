#pragma once
#include "PolarBear.h"

struct Player : PolarBear {
    using PolarBear::PolarBear;
    int stamina = 100, maxStamina = 100;
    int level = 1, xp = 0, xpNeed = 100, fish = 3;
    int meals = 0, caught = 0, fights = 0;
    static constexpr int FishXP = 35;
    bool fed() const { return meals > 0 || fish > 0; }
    void drain(Terrain terrain);
    bool eat();
    void feed(int energy);
    void hibernate();
};
