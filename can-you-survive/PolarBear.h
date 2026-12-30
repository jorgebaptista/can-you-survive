#pragma once
#include "Tile.h"

// Movement runs at a fixed rate. Keep both cells reserved until a step finishes.
constexpr int Hz = 60;
struct PolarBear {
    explicit PolarBear(Cell start);
    Cell origin, target;
    int direction = 3;
    int remaining = 0, duration = 1, hit = 0;
    int health = 100, maxHealth = 100, damage = 5;
    bool occupies(Cell p) const;
    bool step(int dir, int ticks);
    void advance();
    void hurt(int amount);
    Point position() const;
    Cell cell() const;
};
