#include "Engine.h"
#include "route.h"
#include <fstream>
#include <iostream>
#include <stdexcept>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#endif

struct Playtest {
    static void run(bool record)
    {
        Engine e;
        sf::RenderTexture t;
        auto size = [&](unsigned w, unsigned h) {
            e.resize({w,h});
            if (!t.create(w,h)) throw std::runtime_error("Render texture failed");
        };
        auto capture = [&](std::string name) {
            e.draw(t);
            t.display();
            if (!t.getTexture().copyToImage().saveToFile(name + ".png"))
                throw std::runtime_error("Could not save " + name);
        };
        using K = sf::Keyboard;
        size(1280,720);
        capture("menu");
        e.key(K::Enter);
        capture("intro");
        e.key(K::Enter);
        auto event = [&](sf::Event::EventType type, K::Key key = K::Unknown) {
            sf::Event ev{};
            ev.type = type;
            ev.key.code = key;
            e.input(ev);
        };
        auto pressQ = [&] { event(sf::Event::KeyPressed, K::Q); };
        auto releaseQ = [&] { event(sf::Event::KeyReleased, K::Q); };
        auto& rest = e.session.emplace(e.world, 1u);
        rest.enemies.clear();
        pressQ();
        if (e.resting) throw std::runtime_error("Rested without a meal");
        releaseQ();
        rest.player.fish = 1;
        pressQ();
        if (e.resting) throw std::runtime_error("Rested with a hungry cub");
        releaseQ();
        rest.cubFed = true;
        pressQ();
        e.tick();
        if (rest.ticks != 6) throw std::runtime_error("Rest did not advance");
        capture("rest");
        releaseQ();
        e.tick();
        if (rest.ticks != 7) throw std::runtime_error("Rest continued on release");
        pressQ();
        event(sf::Event::LostFocus);
        event(sf::Event::GainedFocus);
        if (e.resting || rest.phase != Phase::Paused) throw std::runtime_error("Rest on focus loss");
        e.key(K::Space);
        pressQ();
        rest.enemies.emplace_back(rest.player.cell() + Directions[3], 1);
        e.tick();
        if (e.resting || rest.ticks != 8) throw std::runtime_error("Skipped rival warning");
        releaseQ();
        for (int i = 0; i < Enemy::Warning/2; ++i) e.tick();
        capture("threat");
        rest.enemies.emplace_back(rest.player.cell() + Directions[2], 1);
        for (auto& bear : rest.enemies) bear.windup = Enemy::Warning - 5;
        capture("surrounded");
        rest.enemies.clear();
        rest.player.stamina = Run::RestThreshold + 1;
        pressQ();
        for (int i = 0; i < Hz; ++i) e.tick();
        if (e.resting || rest.player.stamina > Run::RestThreshold)
            throw std::runtime_error("Low stamina rest");
        releaseQ();
        rest.player.stamina = 80;
        rest.ticks = Run::Dusk - 3;
        pressQ();
        e.tick();
        pressQ();
        if (e.resting || !rest.dark() || rest.ticks != Run::Dusk || rest.phase != Phase::Playing)
            throw std::runtime_error("Rest skipped night");
        releaseQ();
        pressQ();
        if (rest.phase != Phase::Waking) throw std::runtime_error("Night Q failed");
        for (bool cancel : {false,true}) {
            e.reset();
            auto& step = *e.session;
            step.enemies.clear();
            step.cubFed = true;
            step.player.fish = 1;
            step.map.at(step.player.cell() + Directions[3]) = Terrain::Snow;
            pressQ();
            e.key(K::D);
            e.tick();
            if (e.resting || step.ticks != 1) throw std::runtime_error("Movement during rest");
            releaseQ();
            step.ticks = Run::Dusk;
            pressQ();
            releaseQ();
            if (!e.pendingSleep) throw std::runtime_error("Last step ignored");
            if (cancel) e.key(K::A);
            for (int i = 0; i < Hz/2; ++i) e.tick();
            if (step.phase != (cancel ? Phase::Playing : Phase::Waking))
                throw std::runtime_error("Last step sleep failed");
        }
        e.reset();
        auto& edge = e.session.emplace(e.world, 1u);
        for (int i = 0; i < 90; ++i) edge.tick(0);
        e.key(K::E);
        capture("north");
        edge.enemies = {Enemy(edge.player.cell() + Directions[3], 1)};
        e.tick();
        capture("north-threat");
        edge.enemies.front().windup = Enemy::Warning - 1;
        edge.player.health = 1;
        e.tick();
        e.key(K::R);
        if (edge.phase != Phase::Lost) throw std::runtime_error("Retried after a fatal hit");
        e.reset();
        e.session.emplace(e.world, 2u);
        event(sf::Event::KeyPressed, K::D);
        event(sf::Event::KeyReleased, K::D);
        e.tick();
        if (!e.session->player.remaining) throw std::runtime_error("Tap lost");
        event(sf::Event::LostFocus);
        event(sf::Event::GainedFocus);
        e.tick();
        if (e.session->ticks != 1 || e.session->phase != Phase::Paused)
            throw std::runtime_error("Focus loss failed");
        e.key(K::Space);
        for (int i = 0; i < 330; ++i) e.tick();
        capture("play");
        size(1024,768);
        e.key(K::Escape);
        capture("paused");
        e.key(K::Escape);
        for (int i : {2,3,4}) {
            e.menuChoice(i-1);
            capture("page" + std::to_string(i));
            e.key(K::Escape);
        }
        e.reset();
        size(1920,1080);
        event(sf::Event::KeyPressed, K::Space);
        event(sf::Event::KeyPressed, K::Space);
        if (e.session->phase != Phase::Paused) throw std::runtime_error("Pause repeated");
        event(sf::Event::KeyReleased, K::Space);
        e.key(K::Space);
        for (int i = 0; i < Hz*180 && e.session->phase == Phase::Playing; ++i) e.tick();
        if (e.session->phase != Phase::Lost) throw std::runtime_error("Idle run did not end");
        capture("lost");
        e.key(K::R);
        if (e.session->phase != Phase::Lost) throw std::runtime_error("Attack skipped the ending");
        std::ofstream clip;
        if (record) clip.open("walk.rgba", std::ios::binary);
        size(1366,768);
        for (int retry = 0; retry < 2; ++retry) {
            e.key(K::Enter);
            auto& game = *e.session;
            if (game.year != 1 || game.player.xp || game.player.fish != 0 || game.ticks)
                throw std::runtime_error("Retry failed");
            // Use reproducible inputs, including a real return to snow each winter.
            e.session.emplace(e.world, retry ? 42u : 2u);
            auto& attempt = *e.session;
            for (int step = 0; step < 600*Hz && attempt.phase != Phase::Survived; ++step) {
                if (attempt.phase == Phase::Lost) throw std::runtime_error("Fishing run ended early");
                if (attempt.phase == Phase::Waking) {
                    if (!retry && attempt.year == 10) capture("wake");
                    e.key(K::Space);
                }
                int move = nextMove(attempt, Strategy::Cautious);
                if (move == HibernateAction) {
                    e.draw(t);
                    t.display();
                    if (!retry && attempt.year == 9) capture("night");
#ifdef _WIN32
                    PROCESS_MEMORY_COUNTERS_EX counters{};
                    if (!GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&counters), sizeof(counters)))
                        throw std::runtime_error("Memory check failed");
                    std::cout << retry << " year " << attempt.year << " private KiB " << counters.PrivateUsage/1024 << '\n';
#endif
                    e.key(K::Q);
                    continue;
                }
                e.queued = move;
                e.tick();
                if (step % 60 == 0) { e.draw(t); t.display(); }
                if (!retry && attempt.year == 9) {
                    if (attempt.ticks == 360) capture("journey");
                    if (attempt.ticks == 810) capture("carry");
                    if (record && attempt.ticks >= 612 && attempt.ticks < 972 && attempt.ticks % 4 == 0) {
                        e.draw(t);
                        t.display();
                        auto pixels = t.getTexture().copyToImage();
                        clip.write(reinterpret_cast<const char*>(pixels.getPixelsPtr()), 1366*768*4);
                        if (!clip) throw std::runtime_error("Could not save gameplay clip");
                    }
                }
            }
            if (attempt.phase != Phase::Survived) throw std::runtime_error("Ten winters failed");
            capture("ending");
            e.key(K::R);
            if (attempt.phase != Phase::Survived) throw std::runtime_error("Attack skipped the ending");
        }
        e.key(K::Escape);
        if (e.session || e.page != Engine::Page::Menu) throw std::runtime_error("Menu failed");
    }
};

int main(int argc, char** argv) try {
    Playtest::run(argc == 2 && std::string(argv[1]) == "--record");
    return 0;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
