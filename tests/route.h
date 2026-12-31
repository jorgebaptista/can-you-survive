#pragma once
#include "Run.h"
#include <algorithm>
#include <queue>

enum class Strategy { Fish, Mixed, Fight, Hunter, Cautious, Stationary };
constexpr int HibernateAction = -2;

// Find the first step to the closest reachable goal, respecting both ends of a rival's step.
template<class GoalTest>
int routeStep(const Run& run, Strategy strategy, GoalTest goal)
{
    struct Step { Cell cell; int first; };
    std::queue<Step> pending;
    bool seen[Tilemap::Side][Tilemap::Side]{};
    Cell here = run.player.cell();
    seen[here.x][here.y] = true;
    pending.push({here, -1});
    while (!pending.empty()) {
        Step step = pending.front();
        pending.pop();
        if (goal(step.cell)) return step.first;
        for (int d = 0; d < 4; ++d) {
            Cell p = step.cell + Directions[d];
            if (!Tilemap::contains(p) || seen[p.x][p.y]) continue;
            seen[p.x][p.y] = true;
            if (std::any_of(run.enemies.begin(), run.enemies.end(),
                [p](const Enemy& bear){ return bear.occupies(p); })) continue;
            // Walking through a fishing spot would feed the hunter automatically.
            if (strategy == Strategy::Hunter && std::any_of(run.fish.begin(), run.fish.end(),
                [p](Fish f){ return f.sea && f.cell == p; })) continue;
            pending.push({p, step.first < 0 ? d : step.first});
        }
    }
    return -1;
}

// Feed both bears, then return to snow.
inline int winterMove(Run& run, Strategy strategy)
{
    if (run.player.stamina < 70 && run.player.fish) run.eat();
    if (run.player.remaining) return -1;
    if (run.dark() && run.familyFed() && run.terrain() == Terrain::Snow) return HibernateAction;
    if (strategy == Strategy::Stationary) return -1;
    const bool fishing = strategy == Strategy::Cautious;
    auto food = [=](Fish f){ return f.sea == fishing; };
    if ((!fishing || !run.familyFed()) && std::any_of(run.fish.begin(), run.fish.end(), food)) {
        int move = routeStep(run, strategy, [&](Cell p){
            return std::any_of(run.fish.begin(), run.fish.end(),
                [&](Fish f){ return food(f) && f.cell == p; });
        });
        if (move >= 0) return move;
    }
    if (run.familyFed()) {
        if (!fishing && run.targetIndex() >= 0) run.attack();
        if (run.terrain() == Terrain::Snow) return -1;
        return routeStep(run, strategy, [&](Cell p){ return run.map.at(p) == Terrain::Snow; });
    }
    // Wait for the next catch on solid ground so the cub can rest.
    if (fishing && run.terrain() == Terrain::Water)
        return routeStep(run, strategy, [&](Cell p){ return run.map.at(p) != Terrain::Water; });
    if (fishing || run.enemies.empty()) return -1;
    if (run.targetIndex() >= 0) {
        run.attack();
        return -1;
    }
    return routeStep(run, strategy, [&](Cell p){
        return std::any_of(run.enemies.begin(), run.enemies.end(),
            [p](const Enemy& bear){ return distance(p, bear.cell()) == 1; });
    });
}

// A test player using only available actions, without injecting food, XP or time.
inline int nextMove(Run& run, Strategy strategy = Strategy::Fish)
{
    if (strategy == Strategy::Hunter || strategy == Strategy::Cautious || strategy == Strategy::Stationary)
        return winterMove(run, strategy);
    if (strategy != Strategy::Fish && run.targetIndex() >= 0 &&
        (strategy == Strategy::Fight || run.player.health >= 40)) run.attack();
    if (run.player.stamina < 70 && run.player.fish) run.eat();
    int move = -1;
    if (!run.player.remaining) {
        if (run.dark() && run.familyFed() && run.terrain() == Terrain::Snow) {
            return HibernateAction;
        }
        Cell here = run.player.cell(), goal = run.nearestSnow();
        if (((strategy == Strategy::Fight && !run.familyFed()) ||
             (strategy == Strategy::Mixed && run.targetIndex() >= 0 && !run.dark() && run.player.health >= 40))
             && !run.enemies.empty()) {
            goal = run.enemies.front().cell();
            if (run.targetIndex() >= 0) goal = here;
        } else if ((!run.dark() || !run.familyFed()) && !run.fish.empty()) {
            auto cost = [&](Cell p) { return std::abs(p.x-here.x) + std::abs(p.y-here.y); };
            goal = std::min_element(run.fish.begin(), run.fish.end(),
                [&](Fish a, Fish b){ return cost(a.cell) < cost(b.cell); })->cell;
        }
        int best = 1000;
        for (int d = 0; d < 4; ++d) {
            Cell p = here + Directions[d];
            if (!Tilemap::contains(p)) continue;
            int cost = std::abs(p.x-goal.x) + std::abs(p.y-goal.y);
            for (auto& bear : run.enemies) if (bear.occupies(p)) cost += 100;
            if (goal != here && cost < best) { move = d; best = cost; }
        }
    }
    return move;
}
