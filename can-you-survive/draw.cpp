#include "Engine.h"
#include <algorithm>
#include <cmath>

namespace {
const sf::Color Ink(10,34,51), Gold(255,198,62);

void triangle(sf::RenderTarget& t, Point p, float r, sf::Color color)
{
    const sf::Vertex vertices[] = {{p+Point(0,-r),color},
        {p+Point(-r,r),color}, {p+Point(r,r),color}};
    t.draw(vertices,3,sf::Triangles);
}
}

void Engine::home(sf::RenderTarget& t, Point p, float r)
{
    box(t,p.x-.8f*r,p.y-.2f*r,1.6f*r,1.2f*r,Ink);
    triangle(t,p-Point(0,.45f*r),1.2f*r,Ink);
    box(t,p.x-.6f*r,p.y,1.2f*r,.8f*r,Gold);
    triangle(t,p-Point(0,.4f*r),.8f*r,Gold);
    box(t,p.x-.2f*r,p.y+.2f*r,.4f*r,.8f*r,Ink);
}

void Engine::mapArt(sf::RenderTarget& t, const Tilemap& grid, Point top, int size, bool live)
{
    const float s = float(size), edge = s*Tilemap::Side;
    box(t,top.x-6,top.y-6,edge+12,edge+12,sf::Color(9,31,54));
    const sf::Color colors[] = {{245,253,255}, {85,179,211}, {27,71,112}};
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
                cache.mesh[vertex++] = sf::Vertex(p+d,colors[int(terrain)]);
        }
    }
    cache.size = size;
    sf::RenderStates states;
    states.transform.translate(top);
    t.draw(cache.mesh,states);
    Point den = top + (Point(world.spawns.player) + Point(.5f,.5f))*s;
    auto mark = [&](Cell p, float radius, sf::Color color) {
        Point v = top + (Point(p) + Point(.5f,.5f))*s;
        box(t,v.x-radius-2,v.y-radius-2,2*radius+4,2*radius+4,Ink);
        box(t,v.x-radius,v.y-radius,2*radius,2*radius,color);
    };
    if (live) {
        for (auto f : session->fish) mark(f.cell, 3, sf::Color(255,164,92));
        const Cell player = session->player.cell();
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
        mark(player,5,sf::Color(255,244,76));
    } else home(t,den,10);
}

void Engine::landscape(sf::RenderTarget& t)
{
    auto& run = *session;
    auto pos = run.player.position();
    const float farEdge = (Tilemap::Side-.5f)*TileSize;
    camera.setCenter(std::clamp(pos.x, 896.f, farEdge-960),
                     std::clamp(pos.y, 416.f, farEdge-480));
    t.setView(camera);
    auto top = camera.getCenter() - camera.getSize()/2.f;
    sf::Sprite tile;
    tile.setOrigin(128,128);
    tile.setScale(.5f,.5f);
    for (int y = 0; y < Tilemap::Side; ++y) {
        for (int x = 0; x < Tilemap::Side; ++x) {
            Point p = center({x,y});
            if (p.x+64 < top.x || p.x-64 > top.x+1920 || p.y+64 < top.y || p.y-64 > top.y+960) continue;
            tile.setTexture(tiles[int(run.map.at({x,y}))], true);
            tile.setPosition(p);
            t.draw(tile);
        }
    }
    // Only the first hit can land. Show the eight cells around that rival.
    const int target = run.targetIndex();
    if (target >= 0 && run.enemies[target].windup) {
        const auto centerCell = run.enemies[target].cell();
        const sf::Color danger(254,96,60,55);
        for (int dy = -1; dy <= 1; ++dy) {
            for (int dx = -1; dx <= 1; ++dx) {
                const auto at = centerCell + Cell(dx,dy);
                if (at == centerCell || !Tilemap::contains(at)) continue;
                auto p = center(at);
                box(t,p.x-61,p.y-61,122,122,danger);
            }
        }
    }
    home(t,center(world.spawns.player)+Point(-44,-40),14);
    for (Fish f : run.fish) {
        sf::Sprite sprite(food[f.sea]);
        sprite.setOrigin(10,10);
        sprite.setScale(2.6f,2.6f);
        sprite.setPosition(center(f.cell));
        t.draw(sprite);
    }
    auto bear = [&](const PolarBear& b, const Sheets& sheets) {
        int frame = b.remaining ? run.ticks / 12 % 6 : 0;
        sf::Sprite sprite(sheets[b.direction], {64*frame,0,64,64});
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

    // Keep warnings above the hit animation and inside the camera.
    for (int i = 0; i < int(run.enemies.size()); ++i) {
        const auto& b = run.enemies[i];
        auto p = b.position();
        if (p.y < top.y || p.y > top.y+camera.getSize().y) continue;
        if (b.health < b.maxHealth || i == target) {
            const float y = std::max(top.y+3,p.y-49);
            box(t,p.x-42,y,84,10,Ink);
            box(t,p.x-42,y,84.f*b.health/b.maxHealth,10,sf::Color(243,96,98));
        }
        const float y = std::min(p.y+43,top.y+camera.getSize().y-24);
        if (i == target) {
            const float x = b.windup ? p.x-40 : p.x;
            box(t,x-18,y-18,36,36,Ink);
            box(t,x-15,y-15,30,30,sf::Color(125,246,220));
            label(t,"R",x,y,23,Ink,true);
        }
        if (b.windup && i != target) {
            triangle(t,{p.x,y},16.f,Ink);
            triangle(t,{p.x,y+1},11.f,Gold);
        } else if (b.windup) {
            const float x = p.x+20;
            const bool soon = Enemy::Warning-b.windup <= Hz/2;
            const sf::Color alert = soon ? sf::Color(255,104,86) : Gold;
            box(t,x-39,y-20,78,40,Ink);
            triangle(t,{x-22,y-6},soon ? 14.f : 11.f,alert);
            label(t,"!",x-22,y-3,16,Ink,true);
            label(t,"-"+std::to_string(b.damage),x+14,y-5,21,sf::Color::White,true);
            box(t,x-35,y+10,70,7,sf::Color(66,86,103));
            box(t,x-35,y+10,70.f*b.windup/Enemy::Warning,7,alert);
        }
    }
    t.setView(hud);
    if (run.ticks >= Run::Twilight) {
        float blend = std::min(1.f, float(run.ticks - Run::Twilight) / (Run::Dusk - Run::Twilight));
        box(t,0,120,1920,960,sf::Color(11,27,73,sf::Uint8(91*blend)));
    }
    // Keep the map in the opposite corner when the player approaches the edge.
    mapArt(t,run.map,{pos.x-top.x > 1600 ? 34.f : 1706.f,866},6,true);
    status(t);
}

void Engine::draw(sf::RenderTarget& t)
{
    t.clear(sf::Color(6,21,38));
    t.setView(hud);
    if (page != Page::Game) pageArt(t);
    else if (session->phase == Phase::Survived || session->phase == Phase::Lost) ending(t);
    else landscape(t);
}
