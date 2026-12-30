#pragma once
#include "Enemy.h"
#include "Fish.h"
#include "Tilemap.h"
#include <random>

// All ten grids are validated before the first turn and reused across retries.
struct World {
    Spawns spawns = loadSpawns();
    std::vector<Tilemap> winters;
    World();
};

enum class Phase { Playing, Paused, Waking, Lost, Survived };
enum class Cue { None, Catch, Hit, Dusk, Blocked, Winter };

// One self-contained playthrough. No renderer, wall clock or OS input required.
class Run {
public:
    static constexpr int Dusk = 30 * Hz;
    Run(const World& world, unsigned seed);
    Phase phase = Phase::Playing;
    int year = 1, ticks = 0;
    Player player;
    Tilemap map;
    std::vector<Enemy> enemies;
    std::vector<Fish> fish;
    std::string notice;
    Cue cue = Cue::None;
    bool lostToRival = false;

    void tick(int direction = -1);
    void eat();
    void attack();
    void hibernate();
    void pause();
    bool dark() const { return ticks >= Dusk; }
    Terrain terrain() const { return map.at(player.cell()); }
    std::string winterHint() const;
    int targetIndex() const;
    Cell nearestSnow() const;
private:
    const World& world;
    std::mt19937 random;
    int attackWait = 0, eatWait = 0, noticeTime = 0, dangerWait = 0;
    void tell(const std::string& text, Cue sound);
    void beginYear(Cell home);
    bool vacant(Cell p) const;
    Cell pick(const std::vector<Cell>& options);
    void spawnEnemy();
    void moveEnemy(Enemy& bear);
    void updateFood();
    void updateTerrain();
};
