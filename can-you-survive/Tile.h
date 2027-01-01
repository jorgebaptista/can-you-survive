#pragma once
#include <SFML/System/Vector2.hpp>
#include <array>
#include <vector>

using Cell = sf::Vector2i;
using Point = sf::Vector2f;
constexpr int TileSize = 128;
enum class Terrain { Snow, Ice, Water };
constexpr int Years = 10;
constexpr int Goal = 7;

Point center(Cell cell);
Cell nearestCell(Point point);
int distance(Cell a, Cell b); // King moves, including diagonals.
inline const std::array<Cell, 4> Directions{{{0,-1}, {0,1}, {-1,0}, {1,0}}};
