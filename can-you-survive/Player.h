#pragma once
#include "PolarBear.h"

struct Player : PolarBear {
    using PolarBear::PolarBear;
    int stamina = 100, maxStamina = 100;
    int level = 1, xp = 0, xpNeed = 100, fish = 0;
    int meals = 0, caught = 0, fights = 0;
    static constexpr int FishXP = 35;
    bool fed() const { return meals > 0 || fish > 0; }
    static constexpr int WalkCost = 2, SwimCost = 16, CarryCost = 24;
    // Charge the occupied terrain once per fixed tick.
    void drain(Terrain terrain, int waterCost = SwimCost);
    // Rival hits postpone the next passive heal.
    void hurt(int amount);
    bool eat();
    void feed(int energy);
    void hibernate();
private:
    int costRemainder = 0;
    int healWait = Hz;
};
