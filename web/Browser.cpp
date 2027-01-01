#include "Engine.h"
#include <emscripten.h>
#include <exception>
#include <cmath>

EM_JS(void, toggleScreen, (), { Module.toggleScreen(); });
EM_JS(void, reportFailure, (const char* reason), { Module.fail(UTF8ToString(reason)); });

// Keep the engine alive between animation frames. DOM events act on exactly
// the same input state as the windowed game, including pause and queued steps.
struct Browser {
    Engine engine;
    gfx::RenderTarget canvas;
    bool dirty = true;
    bool playing() const {
        return engine.animating();
    }
    void frame(double delta) {
        if (!dirty && !playing()) return;
        const int before = engine.session ? engine.session->ticks : 0;
        engine.advance(delta);
        // High refresh displays can request several frames per simulation step.
        if (!dirty && playing() && !engine.inEpilogue() && engine.session->ticks == before) return;
        engine.draw(canvas);
        dirty = false;
    }
    void focus(bool active) {
        engine.focus(active);
        dirty = true;
    }
    void button(int code, bool down) {
        if (code < 0 || code >= gfx::Keyboard::KeyCount) return;
        engine.button(static_cast<gfx::Keyboard::Key>(code), down);
        dirty = true;
    }
    void pointer(double x, double y, bool click) {
        using K = gfx::Keyboard;
        auto hit = [&](int left, int right, int row) {
            return x >= left && x <= right && std::abs(y - row) <= 42;
        };
        const auto page = engine.page;
        if (click && (page == Engine::Page::Menu || page == Engine::Page::Story ||
                      page == Engine::Page::Credits) && hit(1380,1880,1020)) {
            engine.key(x < 1650 ? K::M : K::F);
            dirty = true;
            return;
        }
        if (engine.page == Engine::Page::Menu) {
            if (x < 1080 || x > 1800) return;
            for (int i = 0; i < Engine::MenuItems; ++i) {
                if (std::abs(y - (Engine::MenuFirst + i * Engine::MenuStep)) > 38) continue;
                dirty = dirty || engine.selection != i || click;
                engine.selection = i;
                if (click) engine.menuChoice(i);
                return;
            }
            return;
        }
        if (!click) return;
        if (engine.page != Engine::Page::Game) {
            if (engine.page == Engine::Page::Intro) {
                if (hit(700,1030,843)) engine.key(K::Enter);
                else if (hit(1130,1440,843)) engine.key(K::Escape);
            } else if (engine.page == Engine::Page::Help) {
                if (hit(700,1090,843)) engine.key(K::Escape);
                else if (hit(1250,1480,940)) engine.key(K::M);
                else if (hit(1481,1820,940)) engine.key(K::F);
            } else if (hit(700,1140,843)) engine.key(K::Escape);
        } else {
            const auto phase = engine.session->phase;
            // Clicking back into the frame must not skip the closing scene.
            if (engine.inEpilogue()) return;
            if (phase == Phase::Paused && hit(470,1450,693)) engine.key(x < 960 ? K::Space : K::Escape);
            else if (phase == Phase::Waking && hit(740,1540,790)) engine.key(x < 1130 ? K::Space : K::Escape);
            else if (phase == Phase::Lost && hit(260,1660,992))
                engine.key(x < 830 ? K::Enter : x < 1280 ? K::Num1 : K::Escape);
            else if (phase == Phase::Survived && hit(430,1490,992))
                engine.key(x < 1050 ? K::Enter : K::Escape);
        }
        dirty = true;
    }
};

namespace {
std::optional<Browser> game;
}

extern "C" {
EMSCRIPTEN_KEEPALIVE void start() {
    try {
        game.emplace();
        game->frame(0);
    } catch (const std::exception& e) {
        reportFailure(e.what());
    }
}

EMSCRIPTEN_KEEPALIVE void frame(double seconds) { if (game) game->frame(seconds); }
EMSCRIPTEN_KEEPALIVE void focusGame(int active) { if (game) game->focus(active); }
EMSCRIPTEN_KEEPALIVE void button(int code, int down) { if (game) game->button(code,down); }
EMSCRIPTEN_KEEPALIVE void pointer(double x, double y, int click) { if (game) game->pointer(x,y,click); }
}
