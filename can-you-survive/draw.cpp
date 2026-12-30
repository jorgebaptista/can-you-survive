#include "Engine.h"
#include <algorithm>
#include <cmath>

void Engine::mapArt(sf::RenderTarget& t, const Tilemap& grid, Point top, int size, bool live)
{
    const float s = float(size), edge = s*Tilemap::Side;
    box(t,top.x-6,top.y-6,edge+12,edge+12,sf::Color(9,31,54));
    const sf::Color colors[] = {{245,253,255}, {85,179,211}, {27,71,112}};
    sf::VertexArray mesh(sf::Quads);
    for (int y = 0; y < Tilemap::Side; ++y) {
        for (int x = 0; x < Tilemap::Side; ++x) {
            auto c = colors[int(grid.at({x,y}))];
            Point p = top + Point(x*s,y*s);
            for (Point d : {Point{}, Point{s,0}, Point{s,s}, Point{0,s}}) mesh.append({p+d,c});
        }
    }
    t.draw(mesh);
    auto mark = [&](Cell p, float radius, sf::Color color) {
        Point v = top + (Point(p) + Point(.5f,.5f))*s;
        box(t,v.x-radius-2,v.y-radius-2,2*radius+4,2*radius+4,sf::Color(10,34,51));
        box(t,v.x-radius,v.y-radius,2*radius,2*radius,color);
    };
    if (live) {
        for (auto f : session->fish) mark(f.cell, 3, sf::Color(255,164,92));
        mark(session->player.cell(), 5, sf::Color(255,244,76));
    } else mark(world.spawns.player, 10, sf::Color(255,198,62));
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
    int target = run.targetIndex();
    for (int i = 0; i < int(run.enemies.size()); ++i) {
        auto& b = run.enemies[i];
        bear(b,rivals);
        auto p = b.position();
        if (b.health < b.maxHealth || i == target) {
            box(t,p.x-42,p.y-48,84,10,sf::Color(21,46,68));
            box(t,p.x-42,p.y-48,84.f*b.health/b.maxHealth,10,sf::Color(243,96,98));
        }
        if (b.windup || i == target) {
            box(t,p.x-54,p.y+34,108,30,sf::Color(25,41,62));
            box(t,p.x-54,p.y+34,108.f*b.windup/Enemy::Warning,30,sf::Color(183,54,49));
            label(t,i == target ? "R   Hit" : "!",p.x,p.y+49,20,sf::Color::White,true);
        }
    }
    bear(run.player,hero);
    t.setView(hud);
    if (run.dark()) box(t,0,120,1920,960,sf::Color(11,27,73,91));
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
