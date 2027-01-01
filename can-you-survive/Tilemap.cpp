#include "Tilemap.h"
#include <algorithm>
#include <fstream>
#include <stdexcept>

namespace {
std::vector<std::string> rows(std::istream& input, const std::string& file, bool full)
{
    std::vector<std::string> result;
    std::string line;
    while (std::getline(input, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line.size() > Tilemap::Side || result.size() == Tilemap::Side ||
            (full && line.size() != Tilemap::Side) ||
            (!result.empty() && line.size() != result.front().size()) ||
            line.find_first_not_of("012") != std::string::npos)
            throw std::runtime_error(file + " - invalid row " + std::to_string(result.size()+1));
        result.push_back(line);
    }
    if (input.bad() || result.empty() || (full && result.size() != Tilemap::Side))
        throw std::runtime_error(file + " - missing, unreadable or incomplete grid");
    return result;
}

int indexOf(Cell p)
{
    if (!Tilemap::contains(p)) throw std::out_of_range("Tile outside the map");
    return p.y * Tilemap::Side + p.x;
}
}

Tilemap::Tilemap(int year)
{
    if (year < 1 || year > Years) throw std::out_of_range("Invalid winter");
    std::string name = year == 1 ? "map.txt" : "map" + std::to_string(year) + ".txt";
    std::ifstream input(name);
    *this = Tilemap(input, name);
}

Tilemap::Tilemap(std::istream& input, const std::string& file)
{
    int i = 0;
    for (const auto& line : rows(input, file, true))
        for (char c : line) tiles[i++] = static_cast<Terrain>(c - '0');
}

bool Tilemap::contains(Cell p) { return p.x >= 0 && p.y >= 0 && p.x < Side && p.y < Side; }
Terrain& Tilemap::at(Cell p) { return tiles[indexOf(p)]; }
Terrain Tilemap::at(Cell p) const { return tiles[indexOf(p)]; }
int Tilemap::snowCount() const { return int(std::count(tiles.begin(), tiles.end(), Terrain::Snow)); }

std::vector<Cell> Tilemap::matching(Terrain type) const
{
    std::vector<Cell> cells;
    for (int i = 0; i < Side * Side; ++i)
        if (tiles[i] == type) cells.emplace_back(i % Side, i / Side);
    return cells;
}

Spawns readSpawns(std::istream& input)
{
    Spawns result{};
    int players = 0, y = 0;
    for (const auto& line : rows(input, "objects.txt", false)) {
        for (int x = 0; x < int(line.size()); ++x) {
            if (line[x] == '1') { result.player = {x, y}; ++players; }
            if (line[x] == '2') result.enemies.emplace_back(x, y);
        }
        ++y;
    }
    if (players != 1) throw std::runtime_error("objects.txt - expected exactly one player");
    return result;
}

Spawns loadSpawns()
{
    std::ifstream input("objects.txt");
    return readSpawns(input);
}
