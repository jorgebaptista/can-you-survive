#pragma once
#include "Run.h"
#include "Sound.h"
#include "CubGuide.h"
#ifdef __EMSCRIPTEN__
#include "Canvas.h"
#include "Keys.h"
#else
#include <SFML/Graphics.hpp>
namespace gfx = sf;
#endif
#include <optional>

class Engine {
public:
    Engine();
#ifndef __EMSCRIPTEN__
    void run();
#endif
private:
    friend struct Playtest;
    enum class Page { Menu, Story, Help, Credits, Intro, Game };
    static constexpr int MenuItems = 6;
    static constexpr float MenuFirst = 318, MenuStep = 82;
    Mode mode = Mode::Story;
    World world;
    std::optional<Run> session, winterStart;
    static constexpr double EpilogueDuration = 11;
    double epilogueTime = 0;
    float snuggle = 0;
    bool inEpilogue() const;
    bool animating() const;
    void epilogue(gfx::RenderTarget& target);
    void sleepForWinter();
    void requestSleep();
#ifdef __EMSCRIPTEN__
    friend struct Browser;
#else
    sf::RenderWindow window;
    sf::Font font;
    unsigned frameLimit = 60;
    sf::Vector2u windowSize;
    void open();
    void resize(sf::Vector2u size);
    void input(const sf::Event& event);
#endif
    gfx::View hud, camera;
    // Both maps are visible together on the results screen.
    struct MapCache {
        std::array<Terrain, Tilemap::Side * Tilemap::Side> terrain{};
        gfx::VertexArray mesh{gfx::Quads, 4 * terrain.size()};
        int size = 0;
    } firstMap, currentMap;
    gfx::Texture hit;
    std::array<gfx::Texture,4> background;
    void backdrop(gfx::RenderTarget& target);
    std::array<gfx::Texture, 3> tiles;
    std::array<gfx::Texture, 2> food;
    using Sheets = std::array<gfx::Texture, 4>;
    Sheets hero, rivals;
    Page page = Page::Menu;
    int selection = 0, queued = -1;
    std::array<unsigned, gfx::Keyboard::KeyCount> held{};
    unsigned pressOrder = 0;
    bool muted = false, fullscreen = false;
    bool focused = true;
    bool resting = false, pendingSleep = false;
    void focus(bool active);
    void button(gfx::Keyboard::Key code, bool down);
    void key(gfx::Keyboard::Key code);
    void menuChoice(int choice);
    void reset();
    void clearInput();
    void tick();
    void advance(double delta);
    double elapsed = 0;
    Sound sound;
    CubGuide guide;
    void syncAudio();
    void playCue(Cue cue);
    int footfall = 0;
    void draw(gfx::RenderTarget& target);
    void landscape(gfx::RenderTarget& target);
    void status(gfx::RenderTarget& target);
    void waking(gfx::RenderTarget& target);
    void pageArt(gfx::RenderTarget& target);
    void controls(gfx::RenderTarget& target);
    void ending(gfx::RenderTarget& target);
    static void home(gfx::RenderTarget& target, Point p, float radius);
    void mapArt(gfx::RenderTarget& target, const Tilemap& grid, Point top, int size, bool live);
    void label(gfx::RenderTarget& target, const std::string& value, float x, float y,
               unsigned size, gfx::Color color = gfx::Color::White, bool middle = false);
    static void box(gfx::RenderTarget& target, float x, float y, float w, float h, gfx::Color color);
};
