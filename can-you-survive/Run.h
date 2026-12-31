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
enum class Cue { None, Catch, Hit, Dusk, Blocked, Winter, Twilight, Cub };

// One self-contained playthrough. No renderer, wall clock or OS input required.
class Run {
public:
    static constexpr int Dusk = 30 * Hz;
    static constexpr int Twilight = Dusk - 5 * Hz;
    static constexpr int RestThreshold = 20;
    Run(const World& world, unsigned seed);
    Phase phase = Phase::Playing;
    int year = 1, ticks = 0;
    Player player;
    PolarBear cub;
    bool cubFed = false;
    int cubFedAt = -1;
    bool familyFed() const { return cubFed && player.fed(); }
    // A crossing of up to two tiles at walking speed is within the cub's reach.
    bool carrying() const { return swimTicks > Hz; }
    // Compress the trail on landing so the cub comes ashore alongside the adult.
    bool landing() const;
    float carryBlend() const { return float(liftTicks) / LiftTime; }
    Tilemap map;
    std::vector<Enemy> enemies;
    std::vector<Fish> fish;
    std::string notice;
    Cue cue = Cue::None;
    bool lostToRival = false;
    Cell lastShelter;
    int wintersHome = 0;

    void tick(int direction = -1);
    void eat();
    void attack();
    void hibernate();
    void pause();
    bool dark() const { return ticks >= Dusk; }
    Terrain terrain() const { return map.at(player.cell()); }
    std::string winterHint() const;
    int targetIndex() const;
    Cell nearestSnow() const { return nearestSnow(map); }
    Cell springSnow() const { return year < Years ? nearestSnow(world.winters.at(year)) : nearestSnow(); }
    bool canRest() const;
    bool safeUntilDusk() const;
    bool denOpen() const { return map.at(world.spawns.player) == Terrain::Snow; }
    bool atDen() const { return player.cell() == world.spawns.player; }
    bool shelterWillMelt() const;
private:
    const World& world;
    std::mt19937 random;
    int attackWait = 0, eatWait = 0, noticeTime = 0, dangerWait = 0;
    static constexpr int LiftTime = Hz / 4;
    int swimTicks = 0, liftTicks = 0, callWait = 0;
    bool pairedCatch = false;
    bool offerCrossing();
    std::vector<int> returns;
    void tell(const std::string& text, Cue sound);
    void beginYear(Cell home);
    bool vacant(Cell p) const;
    Cell pick(const std::vector<Cell>& options);
    void spawnEnemy();
    void moveEnemy(Enemy& bear);
    void updateFood();
    Cell nearestSnow(const Tilemap& grid) const;
    void updateTerrain();
};
