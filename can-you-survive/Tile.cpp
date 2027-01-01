#include "Tile.h"
#include <algorithm>
#include <cmath>

Point center(Cell cell) { return Point(cell * TileSize); }

Cell nearestCell(Point point)
{
    return {int(std::floor(point.x / TileSize + .5f)), int(std::floor(point.y / TileSize + .5f))};
}

int distance(Cell a, Cell b)
{
    return std::max(std::abs(a.x - b.x), std::abs(a.y - b.y));
}
