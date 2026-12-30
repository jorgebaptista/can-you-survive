#pragma once
#include "Tile.h"
#include <istream>
#include <string>

class Tilemap {
public:
    static constexpr int Side = 30;
    explicit Tilemap(int year = 1);
    Tilemap(std::istream& input, const std::string& file);
    static bool contains(Cell p);
    Terrain& at(Cell p);
    Terrain at(Cell p) const;
    int snowCount() const;
    std::vector<Cell> matching(Terrain type) const;
private:
    std::array<Terrain, Side * Side> tiles{};
};

struct Spawns {
    Cell player;
    std::vector<Cell> enemies;
};

// Object files can describe a smaller rectangle than the terrain.
Spawns readSpawns(std::istream& input);
Spawns loadSpawns();
