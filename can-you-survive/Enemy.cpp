#include "Enemy.h"

Enemy::Enemy(Cell position, int year) : PolarBear(position)
{
    health = maxHealth = 75 + (year - 1) * 4;
    damage = 6 + (year - 1) / 2;
}

bool Enemy::adjacent(const PolarBear& other) const
{
    return distance(cell(), other.cell()) == 1;
}
