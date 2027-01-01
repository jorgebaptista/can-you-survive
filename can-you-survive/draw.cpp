#include "Engine.h"
#include <algorithm>
#include <cmath>

namespace {
const gfx::Color Ink(10,34,51), Gold(255,198,62);

void triangle(gfx::RenderTarget& t, Point p, float r, gfx::Color color)
{
    const gfx::Vertex vertices[] = {{p+Point(0,-r),color},
        {p+Point(-r,r),color}, {p+Point(r,r),color}};
    t.draw(vertices,3,gfx::Triangles);
}
}

void Engine::home(gfx::RenderTarget& t, Point p, float r)
{
    box(t,p.x-.8f*r,p.y-.2f*r,1.6f*r,1.2f*r,Ink);
    triangle(t,p-Point(0,.45f*r),1.2f*r,Ink);
    box(t,p.x-.6f*r,p.y,1.2f*r,.8f*r,Gold);
    triangle(t,p-Point(0,.4f*r),.8f*r,Gold);
    box(t,p.x-.2f*r,p.y+.2f*r,.4f*r,.8f*r,Ink);
}

void Engine::mapArt(gfx::RenderTarget& t, const Tilemap& grid, Point top, int size, bool live)
{
    const float s = float(size), edge = s*Tilemap::Side;
    box(t,top.x-6,top.y-6,edge+12,edge+12,gfx::Color(9,31,54));
    const gfx::Color colors[] = {{245,253,255}, {85,179,211}, {27,71,112}};
    auto& cache = (&grid == &world.winters.front()) ? firstMap : currentMap;
    for (int y = 0; y < Tilemap::Side; ++y) {
        for (int x = 0; x < Tilemap::Side; ++x) {
            const int i = y*Tilemap::Side+x;
            const Terrain terrain = grid.at({x,y});
            if (size == cache.size && terrain == cache.terrain[i]) continue;
            cache.terrain[i] = terrain;
            Point p(x*s,y*s);
            int vertex = 4*i;
            for (Point d : {Point{}, Point{s,0}, Point{s,s}, Point{0,s}})
                cache.mesh[vertex++] = gfx::Vertex(p+d,colors[int(terrain)]);
        }
    }
    cache.size = size;
    gfx::RenderStates states;
    states.transform.translate(top);
    t.draw(cache.mesh,states);
    Point den = top + (Point(world.spawns.player) + Point(.5f,.5f))*s;
    auto mark = [&](Cell p, float radius, gfx::Color color) {
        Point v = top + (Point(p) + Point(.5f,.5f))*s;
        box(t,v.x-radius-2,v.y-radius-2,2*radius+4,2*radius+4,Ink);
        box(t,v.x-radius,v.y-radius,2*radius,2*radius,color);
    };
    if (live) {
        for (auto f : session->fish) mark(f.cell, 3, gfx::Color(255,164,92));
        const Cell player = session->player.cell();
        if (session->story() && !session->denOpen()) {
            mark(player,5,gfx::Color(255,244,76));
            return;
        }
        // Anchor the pin at the den, keeping the roof clear of the player.
        auto overlaps = [&](Cell cell, float offset) {
            const Point d = Point(cell-world.spawns.player)*s;
            return std::abs(d.x) < 15 && std::abs(d.y-offset) < 16;
        };
        float offset = 0;
        for (float candidate : {0.f,-16.f,16.f}) {
            if (overlaps(player,candidate)) continue;
            offset = candidate;
            if (std::none_of(session->fish.begin(),session->fish.end(),
                [&](const Fish& f){ return overlaps(f.cell,offset); })) break;
        }
        if (offset != 0) box(t,den.x-1,den.y+std::min(0.f,offset),2,std::abs(offset),Ink);
        home(t,den+Point(0,offset),6);
        mark(player,5,gfx::Color(255,244,76));
    } else home(t,den,10);
}

void Engine::landscape(gfx::RenderTarget& t)
{
    auto& run = *session;
    auto pos = run.player.position();
    const float farEdge = (Tilemap::Side-.5f)*TileSize;
    camera.setCenter(std::clamp(pos.x, 896.f, farEdge-960),
                     std::clamp(pos.y, 416.f, farEdge-480));
    t.setView(camera);
    auto top = camera.getCenter() - camera.getSize()/2.f;
    gfx::Sprite tile;
    tile.setOrigin(128,128);
    tile.setScale(.5f,.5f);
    for (int y = 0; y < Tilemap::Side; ++y) {
        for (int x = 0; x < Tilemap::Side; ++x) {
            Point p = center({x,y});
            if (p.x+64 < top.x || p.x-64 > top.x+1920 || p.y+64 < top.y || p.y-64 > top.y+960) continue;
            const auto terrain = run.map.at({x,y});
            tile.setTexture(tiles[int(terrain)], true);
            tile.setPosition(p);
            t.draw(tile);
        }
    }
    // Only the first hit can land. Show the eight cells around that rival.
    const int target = run.targetIndex();
    if (target >= 0 && run.enemies[target].windup) {
        const auto centerCell = run.enemies[target].cell();
        const gfx::Color danger(254,96,60,55);
        for (int dy = -1; dy <= 1; ++dy) {
            for (int dx = -1; dx <= 1; ++dx) {
                const auto at = centerCell + Cell(dx,dy);
                if (at == centerCell || !Tilemap::contains(at)) continue;
                auto p = center(at);
                box(t,p.x-61,p.y-61,122,122,danger);
            }
        }
    }
    const auto den = center(world.spawns.player);
    const auto goal = run.destination();
    const bool showGoal = run.familyFed() || !run.fish.empty();
    // Mark the exact tile, including when a fish or bear covers its centre.
    auto mark = [&](Cell tile) {
        const Point point = center(tile);
        const gfx::Color accent = run.familyFed() ? Gold : gfx::Color(255,220,99);
        for (int x : {-1,1}) for (int y : {-1,1}) {
            const Point edge = point + Point(x*54.f,y*54.f);
            box(t,edge.x-(x>0 ? 27 : 4),edge.y-4,31,9,Ink);
            box(t,edge.x-4,edge.y-(y>0 ? 27 : 4),9,31,Ink);
            box(t,edge.x-(x>0 ? 25 : 2),edge.y-2,27,5,accent);
            box(t,edge.x-2,edge.y-(y>0 ? 25 : 2),5,27,accent);
        }
    };
    if (run.choosingFish()) { for (const auto& f : run.fish) mark(f.cell); }
    else if (showGoal) mark(goal);
    const bool homeGoal = run.needsDen() && !run.atDen() &&
                          !(guide.active && nearestCell(guide.position) == world.spawns.player);
    if (run.denOpen() || !run.story())
        home(t,homeGoal ? den : den+Point(-40,-39),homeGoal ? 34.f : 17.f);
    Point trail = guide.active ? guide.position : run.cub.position();
    if (run.landing() && !guide.active) {
        const float progress = 1.f - float(run.player.remaining)/run.player.duration;
        trail += (pos-trail)*progress;
    }
    const Point gap = pos-trail;
    const float distance = std::hypot(gap.x,gap.y);
    const float ride = run.carryBlend();
    if (distance > 80 && ride < 1) {
        const Point along = gap/distance, across(-along.y,along.x);
        const float visibility = (1-snuggle)*(1-ride)*std::min(1.f,(distance-80)/48);
        const gfx::Color print(41,97,135,gfx::Uint8(115*visibility));
        for (float side : {-1.f,1.f}) {
            const Point paw = trail + gap*.46f + along*(side*10) + across*(side*6);
            if (run.map.at(nearestCell(paw)) != Terrain::Snow) continue;
            box(t,paw.x-4,paw.y-4,8,8,print);
            for (float toe : {-4.f,0.f,4.f}) {
                const Point p = paw + along*(toe == 0 ? 9.f : 7.f) + across*toe;
                box(t,p.x-1.5f,p.y-1.5f,3,3,print);
            }
        }
    }

    // Let the cub pass beside its parent on reversals. Both axes meet at
    // the same resting spot when the bears share a tile, even on the first step.
    const float room = std::clamp((92-distance)/60,0.f,1.f);
    const Point aside(std::max(0.f,50-std::abs(gap.x)),std::max(0.f,48-std::abs(gap.y)));
    const Point walking = trail + aside*room;
    const Point back = pos + Point(-12.f*Directions[run.player.direction].x,-36);
    const float growth = float(run.year-1)/(Years-1);
    const float scale = .78f + .16f*growth;
    int direction = ride >= .5f ? run.player.direction : run.cub.direction;
    int cubFrame = run.cub.remaining && ride < 1 ? run.ticks/5%6 : 0;
    // Nestle against the near side, including when both bears share a tile.
    const Point offset = walking-pos;
    const float radius = std::hypot(offset.x/46,offset.y/39);
    Point feet = walking + (offset/std::max(1.f,radius)-offset)*snuggle;
    float lift = 0;
    const int fed = run.ticks-run.cubFedAt;
    const int towardParent = std::abs(offset.x) > std::abs(offset.y) ? (offset.x > 0 ? 2 : 3)
                                                                    : (offset.y > 0 ? 0 : 1);
    if (snuggle > .5f && ride == 0) {
        direction = towardParent;
        cubFrame = 0;
    } else if (run.cubFedAt >= 0 && fed >= 0 && fed < Hz/2 && ride < 1) {
        // Two quick bounds, the second smaller. Keep the shadow grounded.
        const int beat = Hz/4;
        const float u = float(fed%beat)/beat;
        lift = (fed < beat ? 14.f : 8.f)*4*u*(1-u)*(1-snuggle);
        cubFrame = fed/5%6;
    } else if (guide.active && !ride) {
        direction = guide.direction;
        cubFrame = guide.moving ? run.ticks/3%6 : 0;
        // Turn back on arrival, then give a little beckoning bounce.
        const int beat = guide.waiting%(2*Hz);
        if (beat > 0 && beat < Hz/4)
            lift = 7*std::sin(3.141593f*beat/(Hz/4))*(1-snuggle);
    } else if (!run.cub.remaining && !run.player.remaining && !ride && !snuggle &&
               run.map.at(run.cub.origin) != Terrain::Water) {
        // Older cubs venture farther forward and look where the adult is headed.
        const int sniff = run.ticks%(4*Hz) - Hz;
        if (sniff >= 0 && sniff < Hz) {
            direction = growth < .5f ? towardParent : run.player.direction;
            const float reach = std::sin(3.141593f*sniff/Hz);
            feet += Point(Directions[direction])*((3+6*growth)*reach);
            lift = -3*reach*reach;
            cubFrame = int(2*reach+.5f);
        }
    }
    gfx::Sprite cub(hero[direction], {64*cubFrame,0,64,64});
    cub.setOrigin(32,32);
    cub.setScale(scale,scale);
    const Point pose = feet - Point(0,lift);
    Point at = pose + (back-pose)*ride;
    const bool swimming = ride == 0 && run.cubLeads() && guide.active &&
                          run.map.at(nearestCell(guide.position)) == Terrain::Water;
    if (swimming) {
        cub.setTextureRect({64*cubFrame,0,64,47});
        at.y += 4*std::sin(run.ticks*.18f);
    }
    cub.setPosition(at);
    if (ride == 0) {
        // A soft contact shadow keeps the small blue silhouette legible on ice.
        if (swimming) {
            for (float side : {-1.f,1.f})
                box(t,at.x+side*22-10,at.y+13,20,3,gfx::Color(156,234,255,200));
        } else box(t,feet.x-24*scale,feet.y+12*scale,48*scale,8*scale,gfx::Color(13,50,82,65));
        t.draw(cub);
    }
    for (Fish f : run.fish) {
        const float age = float(run.ticks-f.spawnedAt)/Hz;
        if (run.story() && f.spawnedAt >= 0 && age < 1) {
            const gfx::Color foam(192,238,255,gfx::Uint8(210*(1-age)));
            const float radius = 23 + 39*age;
            Point last = center(f.cell)+Point(radius,0);
            for (int i = 1; i <= 36; ++i) {
                const float a = 6.2831853f*i/36;
                const Point p = center(f.cell)+Point(radius*std::cos(a),.68f*radius*std::sin(a));
                const gfx::Vertex line[] = {{last,foam},{p,foam}};
                t.draw(line,2,gfx::Lines);
                last = p;
            }
        }
        gfx::Sprite sprite(food[f.sea]);
        sprite.setOrigin(10,10);
        sprite.setScale(2.6f,2.6f);
        sprite.setPosition(center(f.cell));
        t.draw(sprite);
    }
    auto bear = [&](const PolarBear& b, const Sheets& sheets) {
        int frame = b.remaining ? run.ticks / (b.duration / 4 + 1) % 6 : 0;
        gfx::Sprite sprite(sheets[b.direction], {64*frame,0,64,64});
        sprite.setPosition(b.position());
        sprite.setOrigin(32,32);
        sprite.setScale(1.35f,1.35f);
        t.draw(sprite);
        if (b.hit) {
            sprite.setTexture(hit);
            sprite.setTextureRect({64*((30-b.hit)/5),0,64,64});
            t.draw(sprite);
        }
    };
    for (const auto& b : run.enemies) bear(b,rivals);
    bear(run.player,hero);
    if (ride > 0) t.draw(cub);

    // Keep warnings above the hit animation and inside the camera.
    for (int i = 0; i < int(run.enemies.size()); ++i) {
        const auto& b = run.enemies[i];
        auto p = b.position();
        if (p.y < top.y || p.y > top.y+camera.getSize().y) continue;
        if (b.health < b.maxHealth || i == target) {
            const float y = std::max(top.y+3,p.y-49);
            box(t,p.x-42,y,84,10,Ink);
            box(t,p.x-42,y,84.f*b.health/b.maxHealth,10,gfx::Color(243,96,98));
        }
        const float y = std::min(p.y+43,top.y+camera.getSize().y-24);
        if (i == target) {
            const float x = b.windup ? p.x-40 : p.x;
            box(t,x-18,y-18,36,36,Ink);
            box(t,x-15,y-15,30,30,gfx::Color(125,246,220));
            label(t,"R",x,y,23,Ink,true);
        }
        if (b.windup && i != target) {
            triangle(t,{p.x,y},16.f,Ink);
            triangle(t,{p.x,y+1},11.f,Gold);
        } else if (b.windup) {
            const float x = p.x+20;
            const bool soon = Enemy::Warning-b.windup <= Hz/2;
            const gfx::Color alert = soon ? gfx::Color(255,104,86) : Gold;
            box(t,x-39,y-20,78,40,Ink);
            triangle(t,{x-22,y-6},soon ? 14.f : 11.f,alert);
            label(t,"!",x-22,y-3,16,Ink,true);
            label(t,"-"+std::to_string(b.damage),x+14,y-5,21,gfx::Color::White,true);
            box(t,x-35,y+10,70,7,gfx::Color(66,86,103));
            box(t,x-35,y+10,70.f*b.windup/Enemy::Warning,7,alert);
        }
    }
    t.setView(hud);
    if (run.ticks >= Run::Twilight) {
        float blend = std::min(1.f, float(run.ticks - Run::Twilight) / (Run::Dusk - Run::Twilight));
        box(t,0,120,1920,960,gfx::Color(11,27,73,gfx::Uint8(91*blend)));
    }
    // Keep the map in the opposite corner when the player approaches the edge.
    mapArt(t,run.map,{pos.x-top.x > 1600 ? 34.f : 1706.f,866},6,true);
    status(t);
}

void Engine::draw(gfx::RenderTarget& t)
{
    t.clear(gfx::Color(6,21,38));
    t.setView(hud);
    if (page != Page::Game) pageArt(t);
    else if (inEpilogue()) epilogue(t);
    else if (session->phase == Phase::Survived || session->phase == Phase::Lost) ending(t);
    else landscape(t);
}
