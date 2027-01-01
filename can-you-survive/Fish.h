#pragma once
#include "Player.h"

struct Fish {
    Cell cell;
    bool sea;
    bool shoal = false; // Two openings share one catch.
    int spawnedAt = -1; // Only newly opened fishing holes create a ripple.
    // The first catch feeds the cub immediately. Later fish enter the adult's pack.
    void collect(Player& player, bool forCub) const;
};
