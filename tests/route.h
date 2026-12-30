#pragma once
#include "Run.h"
#include <algorithm>

enum class Strategy { Fish, Mixed, Fight };
constexpr int HibernateAction = -2;

// A test player using only available actions, without injecting food, XP or time.
inline int nextMove(Run& run, Strategy strategy = Strategy::Fish)
{
    if (strategy != Strategy::Fish && run.targetIndex() >= 0 &&
        (strategy == Strategy::Fight || run.player.health >= 40)) run.attack();
    if (run.player.stamina < 70 && run.player.fish) run.eat();
    int move = -1;
    if (!run.player.remaining) {
        if (run.dark() && run.player.fed() && run.terrain() == Terrain::Snow) {
            return HibernateAction;
        }
        Cell here = run.player.cell(), goal = run.nearestSnow();
        if (((strategy == Strategy::Fight && !run.player.fed()) ||
             (strategy == Strategy::Mixed && run.targetIndex() >= 0 && !run.dark() && run.player.health >= 40))
             && !run.enemies.empty()) {
            goal = run.enemies.front().cell();
            if (run.targetIndex() >= 0) goal = here;
        } else if ((!run.dark() || !run.player.fed()) && !run.fish.empty()) {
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
