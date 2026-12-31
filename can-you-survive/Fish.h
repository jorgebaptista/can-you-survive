#pragma once
#include "Player.h"

struct Fish {
    Cell cell;
    bool sea;
    // The first catch feeds the cub immediately. Later fish enter the adult's pack.
    void collect(Player& player, bool forCub) const;
};
