#include "Engine.h"

using sf::Color;
using std::to_string;

namespace {
const Color Ink(11, 33, 56, 235), Mint(125, 246, 220), Light(203, 229, 244);
}

void Engine::box(sf::RenderTarget& target, float x, float y, float w, float h, Color color)
{
    sf::RectangleShape rect({w, h});
    rect.setPosition(x, y);
    rect.setFillColor(color);
    target.draw(rect);
}

void Engine::label(sf::RenderTarget& target, const std::string& value, float x, float y,
                   unsigned size, Color color, bool middle)
{
    sf::Text text(value, font, size);
    text.setFillColor(color);
    const auto bounds = text.getLocalBounds();
    text.setOrigin(bounds.left + (middle ? bounds.width/2 : 0), bounds.top + bounds.height/2);
    text.setPosition(x, y);
    target.draw(text);
}

void Engine::backdrop(sf::RenderTarget& t)
{
    for (int i = 0; i < 4; ++i) {
        sf::Sprite part(background[i]);
        part.setPosition((i%2)*960.f, (i/2)*540.f);
        t.draw(part);
    }
}

void Engine::pageArt(sf::RenderTarget& t)
{
    backdrop(t);
    if (page == Page::Menu) {
        box(t, 1110, 170, 660, 738, Ink);
        box(t, 1110, 170, 660, 7, Mint);
        label(t, "Ten winters. One bear.", 1440, 259, 44, Mint, true);
        const char* names[] = {"Play", "Our changing ice", "How to play", "Credits", "Quit"};
        for (int i = 0; i < 5; ++i) {
            float y = 371.f + i * 87;
            if (i == selection) box(t, 1150, y-38, 580, 76, Mint);
            label(t, to_string(i+1), 1180, y, 34, i == selection ? Ink : Mint);
            label(t, names[i], 1255, y, 43, i == selection ? Ink : Color::White);
        }
        label(t, "Arrows   Move     Enter   Select", 1440, 834, 29, Light, true);
    } else {
        box(t, 660, 145, 1200, 775, Ink);
        box(t, 660, 145, 1200, 7, Mint);
        std::string title, copy, prompt = "Esc   Back to menu";
        if (page == Page::Intro) {
            title = "Your first winter";
            copy = "This patch of snow is home. Remember it.\n\n"
                   "Move with WASD. Swim over a fish to store it.\n"
                   "Eat with E or keep it for winter.\n"
                   "Rivals strike after a warning. Step away or fight with R.\n\n"
                   "After dark, stop on white snow and press Q.\n"
                   "You need one meal each winter, eaten or stored.\n"
                   "Sleep to level up. Can you live through all ten?";
            prompt = "Enter   Begin      /      Esc   Back";
        } else if (page == Page::Story) {
            title = "Our changing ice";
            copy = "The white tiles are places where you can sleep.\n"
                   "The blue ice can melt beneath your paws.\n\n"
                   "Every winter you return to a smaller home.\n"
                   "The bear you raise can grow stronger.\n"
                   "The ground it needs keeps disappearing.\n\n"
                   "These ten years tell a story about sea ice loss.\n"
                   "The maps are fictional.";
        } else if (page == Page::Help) {
            title = "How to play";
            copy = "WASD or arrows    Move one tile or hold to walk\n"
                   "E    Eat a fish. Swimming drains stamina fast.\n"
                   "R    Hit the marked rival. Move away before it strikes.\n"
                   "A rival drops a meal. Walk over it to eat.\n"
                   "Q    After 30 seconds, sleep on snow with a meal.\n"
                   "Orange marks food on the map. Gold marks you.\n"
                   "Space    Pause or resume      Esc    Pause, then leave\n"
                   "F11    Fullscreen      M    Sound on or off";
        } else {
            title = "Made together";
            copy = "Programming\nDesmond Delaney  /  Jorge Baptista\n\n"
                   "Art\nIsabelle Rellinghaus\n\n"
                   "Fish   skylerb, O2 The Rescue Assets\n"
                   "Komika Parch   WolfBainX / Apostrophic Labs\n"
                   "Built with C++ and SFML";
        }
        label(t, title, 720, 239, 60, Mint);
        label(t, copy, 720, 548, 35);
        label(t, prompt, 720, 843, 36, Mint);
    }
    box(t, 1380, 990, 500, 60, Ink);
    label(t, muted ? "M   Sound off     F11   Screen" : "M   Sound on     F11   Screen", 1630, 1020, 27, Light, true);
}

void Engine::ending(sf::RenderTarget& t)
{
    const auto& run = *session;
    const auto& first = world.winters.front();
    const auto& p = run.player;
    bool survived = run.phase == Phase::Survived;
    backdrop(t);
    box(t, 0, 0, 1920, 1080, Color(6,23,48,222));
    std::string title = survived ? "You survived. Your home didn't." :
        "You made it to winter " + to_string(run.year) + ".";
    label(t, title, 960, 105, 70, Color::White, true);
    std::string line = survived ? (p.level >= Goal ?
        "You grew stronger. The ice kept shrinking." :
        "You found enough to eat. You couldn't save the ice.") :
        (!run.lostToRival ? "You ran out of strength. Eat before a long swim." :
        "A rival struck you down. Back away when the warning fills.");
    label(t, line, 960, 205, 36, Mint, true);
    auto compare = [&](const Tilemap& grid, int year, float x) {
        mapArt(t, grid, {x,294}, 13, false);
        label(t, "Year " + to_string(year) + "   /   " + to_string(grid.snowCount()) + " snow tiles",
              x+195, 735, 38, Color::White, true);
    };
    compare(first, 1, 396);
    compare(run.map, run.year, 1134);
    label(t, "The gold mark is where you began.", 960, 806, 32, Color(255,209,111), true);
    label(t, "Fish caught   " + to_string(p.caught) + "      Rivals defeated   " + to_string(p.fights) +
          "      Level   " + to_string(p.level), 960, 876, 31, Light, true);
    label(t, "Enter   Try again       /       Esc   Menu", 960, 992, 43, Mint, true);
}

void Engine::status(sf::RenderTarget& t)
{
    const auto& run = *session;
    const auto& p = run.player;
    box(t, 0, 0, 1920, 120, Color(10,32,55));
    auto bar = [&](float x, const std::string& title, int n, int max, Color color) {
        label(t, title + "   " + to_string(n) + "/" + to_string(max), x, 42, 28);
        box(t, x, 76, 254, 15, Color(54,80,103));
        box(t, x, 76, 254.f * std::min(n,max)/max, 15, color);
    };
    label(t, "Year " + to_string(run.year) + " / " + to_string(Years), 35, 40, 35, Mint);
    label(t, run.winterHint(), 35, 85, 23);
    bar(360, "Health", p.health, p.maxHealth, Color(251,114,116));
    bar(665, "Stamina", p.stamina, p.maxStamina, Color(255,207,105));
    label(t, "Fish   " + to_string(p.fish), 977, 41, 32);
    label(t, p.fed() ? "Winter meal ready" : "Need a meal", 977, 83, 25, p.fed() ? Mint : Color(255,207,105));
    label(t, "Level " + to_string(p.level) + (p.level < Goal ? "   /   " + to_string(Goal) : "   Strong"), 1260, 41, 30);
    label(t, "XP   " + to_string(p.xp) + " / " + to_string(p.xpNeed) + "  +" + to_string(p.fish * Player::FishXP), 1260, 83, 25, Light);
    bool wet = run.terrain() == Terrain::Water;
    label(t, wet ? "Water   -16/s" : run.terrain() == Terrain::Snow ? "Snow" : "Thin ice",
          1615, 41, 32, wet ? Color(255,207,105) : Mint);
    label(t, muted ? "Space   /   Muted" : "Space   Pause", 1615, 84, 24, Light);
    if (!run.notice.empty()) {
        box(t, 670, 145, 580, 65, Ink);
        label(t, run.notice, 960, 177, 32, Color::White, true);
    }
    if (run.phase == Phase::Paused || run.phase == Phase::Waking) {
        bool wake = run.phase == Phase::Waking;
        box(t, 0,120,1920,960, Color(5,22,44,106));
        box(t, 425, 374, 1070, 404, Ink);
        label(t, wake ? "Winter " + to_string(run.year) : "Paused", 960, 468, 70, Mint, true);
        std::string hint = "WASD  Move    E  Eat    R  Hit    Q  Hibernate";
        if (wake) {
            int lost = world.winters[run.year-2].snowCount() - run.map.snowCount();
            hint = to_string(lost) + " more snow tiles disappeared.";
            if (world.winters[run.year-2].at(world.spawns.player) != Terrain::Water &&
                run.map.at(world.spawns.player) == Terrain::Water) hint = "Your first den is now open water.";
        }
        label(t, hint, 960, 582, 36, Color::White, true);
        label(t, "Space   Continue       /       Esc   Leave run", 960, 693, 37, Mint, true);
    }
}
