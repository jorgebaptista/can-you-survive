#include "PolarBear.h"
#include <algorithm>

PolarBear::PolarBear(Cell start) : origin(start), target(start) {}

bool PolarBear::occupies(Cell p) const { return origin == p || target == p; }

bool PolarBear::step(int dir, int ticks)
{
    if (remaining || ticks <= 0 || dir < 0 || dir >= int(Directions.size())) return false;
    direction = dir;
    target = origin + Directions[dir];
    duration = remaining = ticks;
    return true;
}

void PolarBear::advance()
{
    if (remaining && --remaining == 0) origin = target;
    if (hit) --hit;
}

void PolarBear::hurt(int amount)
{
    health = std::max(0, health - amount);
    hit = 30;
}

Point PolarBear::position() const
{
    return center(target) + Point((origin - target) * TileSize) * (float(remaining) / duration);
}

Cell PolarBear::cell() const { return nearestCell(position()); }
