#pragma once
#include "Player.h"

struct Fish {
    Cell cell;
    bool sea;
    void collect(Player& player) const;
};
