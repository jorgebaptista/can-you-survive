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

// The three paintings share the same snow at the edges. Lift pale blues
// once at load time, keeping deep water, turquoise ice and sprite art intact.
void loadTile(gfx::Texture& texture, const std::string& name)
{
    std::array<gfx::Uint8,256> lift{};
    for (int i = 0; i < 256; ++i) lift[i] = gfx::Uint8(std::clamp(i-58, 0, 112));
#ifdef __EMSCRIPTEN__
    load(texture, name, 256, 256);
    texture.brightenSnow(lift.data());
#else
    const auto path = "graphics/" + name + ".png";
    sf::Image image;
    if (!image.loadFromFile(path) || image.getSize() != sf::Vector2u(256,256))
        throw std::runtime_error("Missing or invalid image - " + path);
    for (unsigned y = 0; y < 256; ++y) {
        for (unsigned x = 0; x < 256; ++x) {
            auto c = image.getPixel(x,y);
            const int amount = lift[c.r];
            auto brighten = [amount](int v){ return sf::Uint8(v + (255-v)*amount/255); };
            image.setPixel(x,y,{brighten(c.r),brighten(c.g),brighten(c.b),c.a});
        }
    }
    if (!texture.loadFromImage(image)) throw std::runtime_error("Cannot display " + path);
#endif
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
    loadTile(tiles[0], "snow");
    loadTile(tiles[1], "ice");
    loadTile(tiles[2], "water");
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
    if (session) sound.stopAll();
    session.emplace(world, std::random_device{}(), mode);
    winterStart.emplace(*session);
    snuggle = 0;
    elapsed = epilogueTime = 0;
    footfall = 0;
    guide.reset();
    page = Page::Game;
    clearInput();
}

void Engine::requestSleep()
{
    if (session->canRest()) resting = true;
    else sleepForWinter();
}

// Capture the whole start state, including the RNG, before the next input.
void Engine::sleepForWinter()
{
    session->hibernate();
    if (session->phase == Phase::Playing) return;
    guide.reset();
    if (session->phase == Phase::Waking) {
        winterStart.emplace(*session);
        winterStart->phase = Phase::Playing;
        winterStart->cue = Cue::None;
    }
    snuggle = 0;
    clearInput();
}

bool Engine::inEpilogue() const
{
    return session && session->phase == Phase::Survived && epilogueTime < EpilogueDuration;
}

bool Engine::animating() const
{
    return focused && session && (session->phase == Phase::Playing || inEpilogue());
}

void Engine::tick()
{
    if (page != Page::Game || !focused || session->phase != Phase::Playing) return;
    int dir = queued;
    if (dir < 0 && !resting && !pendingSleep) {
        // The newest held direction wins while fingers overlap during a turn.
        using K = gfx::Keyboard;
        const unsigned order[] = {std::max(held[K::W],held[K::Up]), std::max(held[K::S],held[K::Down]),
                                  std::max(held[K::A],held[K::Left]), std::max(held[K::D],held[K::Right])};
        for (int d = 0; d < 4; ++d)
            if (order[d] && (dir < 0 || order[d] > order[dir])) dir = d;
    }
    if (!session->player.remaining) queued = -1;
    if (dir >= 0 && !session->player.remaining) resting = pendingSleep = false;
    snuggle = std::clamp(snuggle + (resting ? .055f : -.075f), 0.f, 1.f);
    // Resolve each accelerated tick so danger can interrupt a single hold.
    for (int step = 0; step < 6; ++step) {
        const auto before = session->terrain();
        session->tick(dir);
        guide.update(*session);
        if (session->terrain() == Terrain::Water && before != Terrain::Water)
            sound.play(Sample::Splash);
        if (session->player.remaining == Run::StepTicks / 2 && session->terrain() == Terrain::Snow)
            sound.play(Sample::Snow, ++footfall % 2 ? .89f : 1.04f);
        if (resting && session->phase == Phase::Playing && session->dark() && session->targetIndex() < 0) {
            sleepForWinter();
            return;
        }
        if (!resting || !session->canRest()) {
            resting = false;
            break;
        }
    }
    if (pendingSleep && !session->player.remaining) {
        pendingSleep = false;
        requestSleep();
    }
}

void Engine::syncAudio()
{
    const bool paused = session && session->phase == Phase::Paused;
    sound.enable(focused && !muted && !paused);
    float gain = 0;
    if (page == Page::Intro) gain = 1;
    if (session && session->phase != Phase::Lost) {
        gain = session->year == Years ? .35f : session->year >= 5 ? .68f : 1.f;
        if (session->phase == Phase::Survived)
            gain *= std::max(0.f,1.f - float(epilogueTime)/2);
    }
    sound.score(gain);
}

void Engine::playCue(Cue cue)
{
    switch (cue) {
    case Cue::Catch: sound.play(Sample::Bite,1.12f); break;
    case Cue::Eat: sound.play(Sample::Bite,.92f); break;
    case Cue::Store: sound.play(Sample::Store); break;
    case Cue::Cub: if (!session->cubLeads()) sound.play(Sample::Cub); break;
    case Cue::Hit: sound.play(Sample::Hit); break;
    case Cue::Blocked: sound.play(Sample::Blocked); break;
    case Cue::Twilight: sound.play(Sample::Warning); break;
    case Cue::Dusk: sound.play(Sample::Wind); break;
    case Cue::Winter:
        if (session->lastShelter != session->player.cell()) sound.play(Sample::Crack,.84f);
        sound.play(Sample::Wind);
        break;
    default: break;
    }
}

void Engine::advance(double delta)
{
    if (inEpilogue()) {
        if (focused) epilogueTime += std::clamp(delta, 0.0, .2);
        syncAudio();
        return;
    }
    // Discard long stalls instead of charging the player for a suspended PC.
    elapsed = focused && session && session->phase == Phase::Playing
        ? elapsed + std::clamp(delta, 0.0, .2) : 0;
    while (elapsed >= 1.0 / Hz) {
        tick();
        elapsed -= 1.0 / Hz;
    }
    syncAudio();
    if (session && session->cue != Cue::None) {
        playCue(session->cue);
        session->cue = Cue::None;
    }
}

#ifndef __EMSCRIPTEN__
void Engine::run()
{
    open();
    sf::Clock clock;
    while (window.isOpen()) {
        bool active = animating();
        sf::Event event{};
        while (window.pollEvent(event)) {
            input(event);
            if (!window.isOpen()) return;
        }
        const float delta = clock.restart().asSeconds();
        advance(active ? delta : 0);
        // Keep static menus, paused games and background windows inexpensive.
        unsigned limit = !focused ? 10 : animating() ? 60 : 24;
        if (limit != frameLimit) {
            window.setFramerateLimit(limit);
            frameLimit = limit;
        }
        draw(window);
        window.display();
    }
}
#endif
