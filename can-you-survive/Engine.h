#pragma once
#include "Run.h"
#include <SFML/Graphics.hpp>
#include <optional>

class Engine {
public:
    Engine();
    void run();
private:
    friend struct Playtest;
    enum class Page { Menu, Story, Help, Credits, Intro, Game };
    World world;
    std::optional<Run> session;
    sf::RenderWindow window;
    sf::View hud, camera;
    // Both maps are visible together on the results screen.
    struct MapCache {
        std::array<Terrain, Tilemap::Side * Tilemap::Side> terrain{};
        sf::VertexArray mesh{sf::Quads, 4 * terrain.size()};
        int size = 0;
    } firstMap, currentMap;
    sf::Font font;
    sf::Texture hit;
    std::array<sf::Texture,4> background;
    void backdrop(sf::RenderTarget& target);
    std::array<sf::Texture, 3> tiles;
    std::array<sf::Texture, 2> food;
    using Sheets = std::array<sf::Texture, 4>;
    Sheets hero, rivals;
    Page page = Page::Menu;
    int selection = 0, queued = -1;
    std::array<bool, sf::Keyboard::KeyCount> held{};
    bool muted = false, fullscreen = false;
    unsigned frameLimit = 60;
    bool focused = true;
    bool resting = false, pendingSleep = false;
    sf::Vector2u windowSize;
    void open();
    void resize(sf::Vector2u size);
    void input(const sf::Event& event);
    void key(sf::Keyboard::Key code);
    void menuChoice(int choice);
    void reset();
    void clearInput();
    void tick();
    void sound(Cue cue);
    void draw(sf::RenderTarget& target);
    void landscape(sf::RenderTarget& target);
    void status(sf::RenderTarget& target);
    void waking(sf::RenderTarget& target);
    void pageArt(sf::RenderTarget& target);
    void ending(sf::RenderTarget& target);
    static void home(sf::RenderTarget& target, Point p, float radius);
    void mapArt(sf::RenderTarget& target, const Tilemap& grid, Point top, int size, bool live);
    void label(sf::RenderTarget& target, const std::string& value, float x, float y,
               unsigned size, sf::Color color = sf::Color::White, bool middle = false);
    static void box(sf::RenderTarget& target, float x, float y, float w, float h, sf::Color color);
};
