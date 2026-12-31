#include "Fish.h"

void Fish::collect(Player& player, bool forCub) const
{
    if (sea) {
        ++player.caught;
        if (forCub) player.xp += Player::FishXP;
        else ++player.fish;
    } else if (!forCub) {
        player.feed(player.maxStamina / 5);
    }
}
