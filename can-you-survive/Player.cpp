#include "Player.h"
#include <algorithm>

void Player::drain(Terrain terrain)
{
    const int cost = terrain == Terrain::Water ? 16 : 2;
    if (stamina > maxStamina * .8f) health = std::min(maxHealth, health + 2);
    if (stamina > 0) stamina = std::max(0, stamina - cost);
    else hurt(cost);
}

void Player::feed(int energy)
{
    ++meals;
    stamina = std::min(maxStamina, stamina + energy);
    if (stamina == maxStamina) health = std::min(maxHealth, health + 10);
}

bool Player::eat()
{
    if (!fish) return false;
    --fish;
    feed(20);
    xp += FishXP;
    return true;
}

void Player::hibernate()
{
    xp += fish * FishXP;
    fish = meals = 0;
    while (xp >= xpNeed) {
        ++level;
        xp -= xpNeed;
        xpNeed = xpNeed * 13 / 10;
        maxHealth += 5;
        maxStamina += 5;
        ++damage;
    }
    health = maxHealth;
    stamina = maxStamina;
}
