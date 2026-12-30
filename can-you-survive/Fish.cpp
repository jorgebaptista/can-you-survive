#include "Fish.h"

void Fish::collect(Player& player) const
{
    if (sea) {
        ++player.fish;
        ++player.caught;
    } else {
        player.feed(player.maxStamina / 5);
    }
}
