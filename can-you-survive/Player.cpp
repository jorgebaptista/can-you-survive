#include "Player.h"
#include <algorithm>

void Player::drain(Terrain terrain, bool carrying)
{
    costRemainder += terrain == Terrain::Water ? (carrying ? CarryCost : SwimCost) : WalkCost;
    const int cost = costRemainder / Hz;
    costRemainder %= Hz;
    const int paid = std::min(stamina, cost);
    stamina -= paid;
    // Exhaustion bypasses the rival hit animation and healing delay.
    if (paid < cost) health = std::max(0, health - (cost - paid));

    if (--healWait == 0) {
        healWait = Hz;
        if (health > 0 && stamina * 5 > maxStamina * 4)
            health = std::min(maxHealth, health + 2);
    }
}

void Player::hurt(int amount)
{
    PolarBear::hurt(amount);
    healWait = 2 * Hz;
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
    feed(25);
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
    costRemainder = 0;
    healWait = Hz;
}
