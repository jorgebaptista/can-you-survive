#include "Engine.h"
#include <algorithm>
#include <stdexcept>

namespace {
void load(gfx::Texture& texture, const std::string& name, unsigned width, unsigned height)
{
    auto path = "graphics/" + name + ".png";
#ifdef __EMSCRIPTEN__
    if (!texture.load(path, width, height))
#else
    if (!texture.loadFromFile(path) || texture.getSize() != sf::Vector2u(width, height))
#endif
        throw std::runtime_error("Missing or invalid image - " + path);
}
}

Engine::Engine()
{
#ifdef __EMSCRIPTEN__
    hud.reset({0,0,1920,1080});
    camera.reset({0,0,1920,960});
    for (int i = 0; i < 4; ++i)
        if (!background[i].load("graphics/menu.png", 960, 540, (i%2)*960, (i/2)*540))
            throw std::runtime_error("Missing or invalid image - graphics/menu.png");
#else
    if (!font.loadFromFile("fonts/KOMIKAP_.ttf"))
        throw std::runtime_error("Missing or invalid font - fonts/KOMIKAP_.ttf");
    // The Windows software OpenGL driver can cap textures at 1024 pixels.
    // Upload the original painting in four pieces without resampling it.
    sf::Image painting;
    if (!painting.loadFromFile("graphics/menu.png") || painting.getSize() != sf::Vector2u(1920,1080))
        throw std::runtime_error("Missing or invalid image - graphics/menu.png");
    for (int i = 0; i < 4; ++i)
        if (!background[i].loadFromImage(painting, {(i%2)*960, (i/2)*540, 960, 540}))
            throw std::runtime_error("Cannot display graphics/menu.png on this OpenGL driver");
#endif
    load(hit, "attack", 384, 64);
    load(tiles[0], "snow", 256, 256);
    load(tiles[1], "ice", 256, 256);
    load(tiles[2], "water", 256, 256);
    load(food[0], "fishland", 20, 20);
    load(food[1], "fishsea", 20, 20);
    int i = 0;
    for (std::string name : {"up", "down", "left", "right"}) {
        load(hero[i], "player/" + name, 384, 64);
        load(rivals[i], "enemy/" + name, 384, 64);
        ++i;
    }
}

#ifndef __EMSCRIPTEN__
void Engine::resize(sf::Vector2u size)
{
    if (!size.x || !size.y) return;
    if (!fullscreen) windowSize = size;
    float scale = std::min(size.x / 1920.f, size.y / 1080.f);
    float w = 1920 * scale / size.x, h = 1080 * scale / size.y;
    hud.reset({0,0,1920,1080});
    hud.setViewport({(1-w)/2, (1-h)/2, w, h});
    camera.reset({0,0,1920,960});
    camera.setViewport({(1-w)/2, (1-h)/2 + h/9, w, h*8/9});
}

void Engine::open()
{
    auto desktop = sf::VideoMode::getDesktopMode();
    if (!windowSize.x) {
        auto width = std::min({1280u, desktop.width * 9/10, desktop.height * 14/10});
        windowSize = {width, width * 9/16};
    }
    window.create(fullscreen ? desktop : sf::VideoMode(windowSize.x, windowSize.y),
                  "Can You Survive?", fullscreen ? sf::Style::Fullscreen : sf::Style::Default);
    if (!window.isOpen()) throw std::runtime_error("Could not create an OpenGL window");
    focused = window.hasFocus();
    frameLimit = 60;
    window.setFramerateLimit(frameLimit);
    window.setKeyRepeatEnabled(false);
    clearInput();
    resize(window.getSize());
}

#endif

void Engine::reset()
{
    session.emplace(world, std::random_device{}());
    page = Page::Game;
    clearInput();
}

void Engine::tick()
{
    if (page != Page::Game || !focused || session->phase != Phase::Playing) return;
    int dir = queued;
    if (dir < 0) {
        using K = gfx::Keyboard;
        if (held[K::W] || held[K::Up]) dir = 0;
        else if (held[K::S] || held[K::Down]) dir = 1;
        else if (held[K::A] || held[K::Left]) dir = 2;
        else if (held[K::D] || held[K::Right]) dir = 3;
    }
    if (!session->player.remaining) queued = -1;
    if (dir >= 0 && !session->player.remaining) resting = pendingSleep = false;
    // Run each tick, including stamina, melts and enemy warnings. Holding Q
    // through sunset must never automatically spend the meal and end a year.
    for (int step = 0; step < 6; ++step) {
        session->tick(dir);
        if (!resting || !session->canRest()) {
            resting = false;
            break;
        }
    }
    if (pendingSleep && !session->player.remaining) {
        pendingSleep = false;
        session->hibernate();
        if (session->phase != Phase::Playing) clearInput();
    }
}

void Engine::advance(double delta)
{
    // Discard long stalls instead of charging the player for a suspended PC.
    elapsed = focused && session && session->phase == Phase::Playing
        ? elapsed + std::clamp(delta, 0.0, .2) : 0;
    while (elapsed >= 1.0 / Hz) {
        tick();
        elapsed -= 1.0 / Hz;
    }
    if (session && session->cue != Cue::None) {
        if (!muted) sound(session->cue);
        session->cue = Cue::None;
    }
}

#ifndef __EMSCRIPTEN__
void Engine::run()
{
    open();
    sf::Clock clock;
    while (window.isOpen()) {
        bool active = focused && session && session->phase == Phase::Playing;
        sf::Event event{};
        while (window.pollEvent(event)) {
            input(event);
            if (!window.isOpen()) return;
        }
        const float delta = clock.restart().asSeconds();
        advance(active ? delta : 0);
        // Keep static menus, paused games and background windows inexpensive.
        unsigned limit = !focused ? 10 : session && session->phase == Phase::Playing ? 60 : 24;
        if (limit != frameLimit) {
            window.setFramerateLimit(limit);
            frameLimit = limit;
        }
        draw(window);
        window.display();
    }
}
#endif
