#include "Engine.h"

using K = gfx::Keyboard;

void Engine::clearInput()
{
    queued = -1;
    resting = pendingSleep = false;
    held.fill(0);
    pressOrder = 0;
}

void Engine::menuChoice(int choice)
{
    switch (choice) {
    case 0: mode = Mode::Story; page = Page::Intro; break;
    case 1: mode = Mode::Survival; page = Page::Intro; break;
    case 2: page = Page::Help; break;
    case 3: page = Page::Story; break;
    case 4: page = Page::Credits; break;
#ifdef __EMSCRIPTEN__
    case 5: toggleScreen(); break;
#else
    case 5: window.close(); break;
#endif
    }
}

void Engine::key(K::Key code)
{
#ifdef __EMSCRIPTEN__
    if (code == K::F) { toggleScreen(); return; }
#else
    if (code == K::F11) { fullscreen = !fullscreen; open(); return; }
#endif
    if (code == K::M) { muted = !muted; syncAudio(); return; }
    if (page == Page::Menu) {
        if (code == K::Up || code == K::W) selection = (selection+MenuItems-1) % MenuItems;
        if (code == K::Down || code == K::S) selection = (selection+1) % MenuItems;
        if (code >= K::Num1 && code <= K::Num6) menuChoice(code - K::Num1);
        else if (code == K::Enter) menuChoice(selection);
        return;
    }
    if (page != Page::Game) {
        if (code == K::Escape) page = Page::Menu;
        else if (code == K::Enter) {
            if (page == Page::Intro) reset();
            else page = Page::Menu;
        }
        return;
    }
    auto& run = *session;
    if (inEpilogue()) {
        if (code == K::Enter || code == K::Escape) epilogueTime = EpilogueDuration;
        return;
    }
    if (run.phase != Phase::Playing && code == K::Escape) {
        sound.stopAll();
        session.reset();
        winterStart.reset();
        page = Page::Menu;
        selection = 0;
        clearInput();
        return;
    }
    if (run.phase == Phase::Lost || run.phase == Phase::Survived) {
        if (run.phase == Phase::Lost && code == K::Enter && winterStart) {
            sound.stopAll();
            session.emplace(*winterStart);
            guide.reset();
            snuggle = 0;
            elapsed = 0;
            clearInput();
        } else if ((run.phase == Phase::Survived && code == K::Enter) ||
                   (run.phase == Phase::Lost && code == K::Num1)) reset();
        return;
    }
    if (code == K::Space || code == K::Escape) {
        clearInput();
        held[code] = ++pressOrder;
        run.pause();
        // A resumed step can land before the next frame's audio update.
        syncAudio();
        return;
    }
    if (run.phase != Phase::Playing) return;
    if (code == K::E && run.story()) return;
    if (code != K::Q) {
        resting = false;
        pendingSleep = false;
    }
    if (code == K::W || code == K::Up) queued = 0;
    if (code == K::S || code == K::Down) queued = 1;
    if (code == K::A || code == K::Left) queued = 2;
    if (code == K::D || code == K::Right) queued = 3;
    if (code == K::R) run.attack();
    if (code == K::E) run.eat();
    if (code == K::Q) {
        queued = -1;
        if (run.player.remaining && run.shelter(run.player.target)) pendingSleep = true;
        else requestSleep();
    }
}

void Engine::focus(bool active)
{
    focused = active;
    elapsed = 0;
    syncAudio();
    if (active) return;
    clearInput();
    if (session && session->phase == Phase::Playing) session->pause();
}

void Engine::button(K::Key code, bool down)
{
    if (code < 0 || code >= K::KeyCount) return;
    if (!down) {
        if (code == K::Q) {
            resting = false;
            if (session && !session->dark()) pendingSleep = false;
        }
        held[code] = false;
    } else if (focused && !held[code]) {
        held[code] = ++pressOrder;
        key(code);
    }
}

#ifndef __EMSCRIPTEN__
void Engine::input(const sf::Event& e)
{
    switch (e.type) {
    case sf::Event::Closed: window.close(); break;
    case sf::Event::Resized: resize({e.size.width, e.size.height}); break;
    case sf::Event::LostFocus: focus(false); break;
    case sf::Event::GainedFocus: focus(true); break;
    case sf::Event::KeyPressed: button(e.key.code, true); break;
    case sf::Event::KeyReleased: button(e.key.code, false); break;
    default: break;
    }
}
#endif
