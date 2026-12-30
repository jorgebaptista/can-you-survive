#pragma once
#include "PolarBear.h"

struct Enemy : PolarBear {
    Enemy(Cell position, int year);
    static constexpr int Warning = 90;
    int windup = 0, cooldown = 0;
    bool adjacent(const PolarBear& other) const;
};
