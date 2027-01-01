#pragma once
#include "Run.h"
#include <cmath>

// Visual steps only. The simulation still owns swimming and carrying.
struct CubGuide {
    Point position{};
    bool active = false, moving = false;
    int direction = 0, waiting = 0;

    // Discard the previous winter's pose.
    void reset() { *this = CubGuide{}; }

    // Advance once immediately after each simulated tick, including accelerated rest.
    void update(const Run& run)
    {
        if (!run.story()) return;
        const Cell here = run.player.cell();
        const bool lead = run.cubLeads() ||
            (run.familyFed() && run.needsDen() && distance(here,run.destination()) <= 3 &&
             !run.carryBlend() && !run.landing() && run.terrain() != Terrain::Water &&
             run.map.at(run.player.target) != Terrain::Water);
        if (!active && !lead) return;
        if (!active) position = run.cub.position();
        active = true;

        Cell step = lead ? run.guideStep() : here;
        if (!run.cubLeads() && run.map.at(step) == Terrain::Water) step = here;
        const Point goal = lead ? center(step) : run.cub.position();
        // Round a corner through the parent's tile, never across a water diagonal.
        const Point origin = center(run.player.origin);
        Point pivot = center(lead ? here : run.player.origin);
        if (position.x != pivot.x && position.y != pivot.y &&
            (position.x == origin.x || position.y == origin.y)) pivot = origin;
        const Point delta = goal-position;
        const Point target = delta.x && delta.y ? pivot : goal;
        const Point gap = target-position;
        const float span = std::hypot(gap.x,gap.y);
        constexpr float speed = float(TileSize)/8;
        position = span <= speed ? target : position + gap*(speed/span);
        moving = position != goal;
        if (!lead && !moving) active = false;
        waiting = moving || step == here ? 0 : waiting+1;
        const Point face = moving ? gap : run.player.position()-position;
        direction = std::abs(face.x) > std::abs(face.y) ? (face.x < 0 ? 2 : 3)
                                                       : (face.y < 0 ? 0 : 1);
    }
};
