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

enum class Mode { Story, Survival };
enum class Phase { Playing, Paused, Waking, Lost, Survived };
enum class Cue { None, Catch, Hit, Dusk, Blocked, Winter, Twilight, Cub, Eat, Store };

// One self-contained playthrough. No renderer, wall clock or OS input required.
class Run {
public:
    static constexpr int Dusk = 30 * Hz;
    static constexpr int Twilight = Dusk - 5 * Hz;
    static constexpr int MealTime = 2 * Hz;
    static constexpr int StepTicks = 18;
    static constexpr int AutoEat = 25;
    Run(const World& world, unsigned seed, Mode mode = Mode::Survival);
    const Mode mode;
    bool story() const { return mode == Mode::Story; }
    int chapter() const { return year == 1 ? 1 : year == 5 ? 2 : 3; }
    int nextYear() const { return story() ? (year == 1 ? 5 : Years) : year + 1; }
    int previousYear() const { return story() ? (year == 5 ? 1 : 5) : year - 1; }
    bool needsDen() const { return story() && year == 1; }
    bool shelter(Cell p) const;
    Cell destination() const;
    // First cardinal step to the goal, or the current cell if there is no route.
    Cell guideStep() const;
    bool choosingFish() const { return !cubFed && fish.size() == 2 && fish.front().shoal; }
    int swimCost() const;
    Phase phase = Phase::Playing;
    int year = 1, ticks = 0;
    Player player;
    PolarBear cub;
    bool cubFed = false;
    int cubFedAt = -1;
    bool familyFed() const { return cubFed && player.fed(); }
    // A crossing of up to two tiles at walking speed is within the cub's reach.
    // In the final chapter the fed cub is strong enough to lead the swim back.
    bool cubLeads() const { return story() && year == Years && familyFed(); }
    bool carrying() const { return !cubLeads() && swimTicks > 2 * StepTicks; }
    // Compress the trail on landing so the cub comes ashore alongside the adult.
    bool landing() const;
    float carryBlend() const { return float(liftTicks) / LiftTime; }
    Tilemap map;
    std::vector<Enemy> enemies;
    std::vector<Fish> fish;
    std::string notice, mealNotice, mealPopup;
    int mealTicks = 0;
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
    Cell springSnow() const { return year < Years ? nearestSnow(world.winters.at(nextYear()-1)) : nearestSnow(); }
    bool canRest() const;
    bool safeUntilDusk() const;
    // Both meals count, but reaching nightfall still requires another catch.
    bool needsExtraFish() const {
        return familyFed() && !player.fish && !safeUntilDusk() && !fish.empty();
    }
    bool denOpen() const { return map.at(world.spawns.player) == Terrain::Snow; }
    bool atDen() const { return player.cell() == world.spawns.player; }
    bool shelterWillMelt() const;
private:
    struct Guide { Cell goal, first; };
    Guide guide() const;
    Cell survivalDestination() const;
    const World& world;
    std::mt19937 random;
    int attackWait = 0, eatWait = 0, noticeTime = 0, dangerWait = 0;
    static constexpr int LiftTime = StepTicks / 2;
    int swimTicks = 0, liftTicks = 0, callWait = 0;
    bool pairedCatch = false;
    bool offerCrossing();
    std::vector<int> returns;
    void meal(const std::string& text, Cue sound, const std::string& popup = {});
    void eatFish(bool automatic);
    void showGain(std::string action, int stamina, int health);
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
