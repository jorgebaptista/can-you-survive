#include "Engine.h"
#include <algorithm>
#include <cmath>

namespace {
float ease(float time, float start, float end)
{
    const float u = std::clamp((time-start)/(end-start),0.f,1.f);
    return u*u*(3-2*u);
}
}

void Engine::epilogue(gfx::RenderTarget& t)
{
    t.setView(hud);
    const float time = float(epilogueTime);
    const Point shelter(session->player.cell()), den(world.spawns.player);
    const Point travel = den-shelter;
    const bool story = session->story();
    const int outward = std::abs(travel.x) > std::abs(travel.y) ? (travel.x < 0 ? 2 : 3)
                                                              : (travel.y < 0 ? 0 : 1);
    const Point forward(Directions[outward]);
    const Point side = forward.x ? Point(0,1) : Point(1,0);
    const float pan = ease(time,1.35f,4.35f);
    const Point focus = shelter + travel*pan;
    // Pull back further on long crossings, then settle on the flooded den.
    const float distance = std::hypot(travel.x,travel.y);
    const float wide = std::clamp(3000.f/std::max(distance,1.f),144.f,352.f);
    const float pitch = 448 + (wide-448)*ease(time,.85f,2.7f)
                            + (352-wide)*ease(time,2.95f,4.55f);
    auto project = [&](Point cell) {
        return Point(960,540) + (cell-focus)*pitch;
    };

    // Adjacent tiles share one rounded edge even during a fractional zoom.
    gfx::Sprite tile;
    for (int y = int(focus.y)-4; y <= int(focus.y)+4; ++y) {
        for (int x = int(focus.x)-8; x <= int(focus.x)+8; ++x) {
            const Cell cell(x,y);
            const Point corner = project(Point(cell)-Point(.5f,.5f));
            const float left = std::round(corner.x), top = std::round(corner.y);
            const Point opposite = project(Point(cell)+Point(.5f,.5f));
            const float right = std::round(opposite.x), bottom = std::round(opposite.y);
            if (right <= 0 || left >= 1920 || bottom <= 144 || top >= 936) continue;
            // In Story the sea has reached the shelter on the side facing home.
            const Point offset = Point(cell)-shelter;
            const bool flooded = story && offset.x*forward.x+offset.y*forward.y > 0;
            const Terrain terrain = !flooded && Tilemap::contains(cell) ? session->map.at(cell) : Terrain::Water;
            tile.setTexture(tiles[int(terrain)],true);
            tile.setPosition(left,top);
            tile.setScale((right-left)/256,(bottom-top)/256);
            t.draw(tile);
        }
    }

    const Point patch = project(shelter);
    auto bear = [&](Point offset, float scale, int direction, int frame) {
        const Point p = patch + offset*pitch;
        const float size = scale*pitch;
        box(t,p.x-size*.24f,p.y+size*.22f,size*.48f,size*.09f,gfx::Color(13,50,82,65));
        gfx::Sprite sprite(hero[direction],{64*frame,0,64,64});
        sprite.setOrigin(32,32);
        sprite.setPosition(p);
        sprite.setScale(size/64,size/64);
        t.draw(sprite);
    };
    if (story) {
        // The familiar dash and glance back. This time there is no next step.
        const float dash = ease(time,.08f,.68f);
        const bool glance = time >= .68f && time < 1.08f;
        const int frame = dash > 0 && dash < 1 ? int(time*16)%6 : 0;
        bear(side*(-.15f)-forward*.08f,.68f,outward,0);
        bear(side*.16f+forward*(.37f*dash-.08f),.47f,glance ? (outward^1) : outward,frame);
    } else {
        bear({-.15f,-.04f},.68f,1,0);
        bear({.18f,.06f},.47f,1,0);
    }

    box(t,0,0,1920,1080,gfx::Color(4,17,34,gfx::Uint8(135*pan)));
    // The seams of the old fishing holes disappear into open water.
    const float sea = ease(time,3.8f,5.75f);
    if (sea > 0) {
        box(t,0,144,1920,792,gfx::Color(9,43,76,gfx::Uint8(255*sea)));
        for (int i = 0; i < 68; ++i) {
            const float wave = .5f + .5f*std::sin(time*1.6f + i*2.7f);
            const float x = float((i*i*73 + i*739)%1970) - 48 + 22*wave;
            const float y = 144.f + float((i*i*29 + i*193)%792) + 6*std::cos(time+i);
            box(t,x,y,22+56*wave,2+wave,gfx::Color(98,170,213,gfx::Uint8(60*sea*wave)));
        }
        // A final ripple marks the place where the house was.
        const float ripple = ease(time,4.55f,7.6f);
        const auto color = gfx::Color(172,221,242,gfx::Uint8(155*sea*(1-ripple)));
        Point last(960,540);
        for (int i = 0; i <= 56; ++i) {
            const float angle = 6.2831853f*i/56;
            const Point p(960+(66+205*ripple)*std::cos(angle),540+(24+48*ripple)*std::sin(angle));
            if (i && ripple > 0 && ripple < 1) {
                const gfx::Vertex line[] = {{last,color},{p,color}};
                t.draw(line,2,gfx::Lines);
            }
            last = p;
        }
    }
    const float memory = ease(time,3.55f,4.2f) * (1-ease(time,4.65f,5.55f));
    if (memory > 0) {
        // A translucent version of the map pin, with the water visible through the door.
        const Point p = project(den);
        const gfx::Color gold(255,198,62,gfx::Uint8(255*memory));
        const gfx::Vertex roof[] = {{p+Point(0,-62),gold},
            {p+Point(-60,-2),gold},{p+Point(60,-2),gold}};
        t.draw(roof,3,gfx::Triangles);
        box(t,p.x-42,p.y-2,84,18,gold);
        box(t,p.x-42,p.y+16,29,34,gold);
        box(t,p.x+13,p.y+16,29,34,gold);
    }

    const gfx::Color ink(4,14,26);
    box(t,0,0,1920,144,ink);
    box(t,0,936,1920,144,ink);
    const float second = ease(time,7.05f,7.65f);
    label(t,"Your cub remembers the way home.",960,1008-32*second,44,
          gfx::Color(203,229,244,gfx::Uint8(255*ease(time,5.8f,6.35f))),true);
    label(t,"There is no home to return to.",960,1040,48,
          gfx::Color(255,255,255,gfx::Uint8(255*second)),true);
    label(t,"Enter to skip",1740,72,30,gfx::Color(203,229,244,
          gfx::Uint8(155*ease(time,1.5f,2.f)*(1-ease(time,7.5f,8.f)))),true);
}
