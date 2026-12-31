#include "Engine.h"
#include <algorithm>

using gfx::Color;
using std::to_string;

namespace {
#ifdef __EMSCRIPTEN__
constexpr auto lastItem = "Fullscreen";
constexpr auto screenKey = "F";
#else
constexpr auto lastItem = "Quit";
constexpr auto screenKey = "F11";
#endif
const Color Ink(11, 33, 56, 235), Mint(125, 246, 220), Light(203, 229, 244), Sun(255,209,111);

std::string bearing(Cell from, Cell to)
{
    const Cell d = to - from;
    std::string result;
    if (d.y) result = to_string(std::abs(d.y)) + (d.y < 0 ? " north" : " south");
    if (d.x) {
        if (d.y) result += "   ";
        result += to_string(std::abs(d.x)) + (d.x < 0 ? " west" : " east");
    }
    return result;
}
}

void Engine::box(gfx::RenderTarget& target, float x, float y, float w, float h, Color color)
{
    const gfx::Vertex vertices[] = {{{x,y},color},{{x+w,y},color},
                                   {{x+w,y+h},color},{{x,y+h},color}};
    target.draw(vertices,4,gfx::Quads);
}

void Engine::label(gfx::RenderTarget& target, const std::string& value, float x, float y,
                   unsigned size, Color color, bool middle)
{
#ifdef __EMSCRIPTEN__
    target.label(value, x, y, size, color, middle);
#else
    gfx::Text text(value, font, size);
    text.setFillColor(color);
    const auto bounds = text.getLocalBounds();
    text.setOrigin(bounds.left + (middle ? bounds.width/2 : 0), bounds.top + bounds.height/2);
    text.setPosition(x, y);
    target.draw(text);
#endif
}

void Engine::backdrop(gfx::RenderTarget& t)
{
    for (int i = 0; i < 4; ++i) {
        gfx::Sprite part(background[i]);
        part.setPosition((i%2)*960.f, (i/2)*540.f);
        t.draw(part);
    }
}

void Engine::controls(gfx::RenderTarget& t)
{
    const bool intro = page == Page::Intro;
    const Color divider(61, 93, 113), keyFace(224, 245, 255), keyShadow(101, 156, 179);
    auto keycap = [&](const std::string& key, float x, float y, float width, bool primary = false) {
        box(t, x, y-24, width, 54, keyShadow);
        box(t, x, y-26, width, 50, primary ? Mint : keyFace);
        label(t, key, x + width/2, y-1, 28, Ink, true);
    };
    auto action = [&](float y, const std::string& name, const std::string& hint) {
        label(t, name, 1018, y-19, 35, Color::White);
        label(t, hint, 1018, y+23, 28, Light);
    };

    box(t, 650, 66, 1210, 948, Ink);
    box(t, 650, 66, 1210, 7, Mint);
    label(t, intro ? "Your first winter" : "How to play", 712, 144, 55, Mint);
    const char* keys[] = {"W","A","S","D"};
    auto movement = [&](float y) {
        for (int i = 0; i < 4; ++i) keycap(keys[i], 712 + 66.f*i, y, 56);
    };
    auto sleep = [&](float y, bool rest) {
        label(t, rest ? "Hold" : "Tap", rest ? 802 : 818, y, 29, Mint);
        keycap("Q", 910, y, 56);
        if (rest) action(y, "Rest on snow", "With food for both, fast-forward to dusk.");
        else action(y, "Hibernate", "At night, sleep on white snow until spring.");
    };

    box(t, 712, 264, 1086, 2, divider);
    box(t, 712, 791, 1086, 2, divider);
    if (intro) {
        label(t, "Two meals. Thirty seconds of daylight.", 712, 218, 31, Sun);
        movement(356);
        action(356, "Catch two fish", "The first feeds your cub. The next is yours.");
        gfx::Sprite fish(food[1]);
        fish.setScale(4,4);
        fish.setPosition(1700,297);
        t.draw(fish);
        sleep(527, true);
        sleep(698, false);
        keycap("Enter", 712, 843, 126, true);
        label(t, "Begin", 860, 843, 32, Mint);
        keycap("Esc", 1150, 843, 86);
        label(t, "Back", 1258, 843, 32);
        gfx::Sprite little(hero[3], {0,0,64,64});
        little.setOrigin(32,32);
        little.setPosition({742,940});
        t.draw(little);
        label(t, "Long swims cost extra. You carry your cub.", 786, 940, 31, Sun);
    } else {
        label(t, "Your cub eats first. Find a second meal for yourself.", 712, 218, 34, Sun);
        movement(324);
        action(324, "Walk or swim", "Arrows work too. Long swims cost extra stamina.");
        keycap("E", 910, 427, 56);
        action(427, "Eat a fish", "Eat a stored fish to restore stamina.");
        keycap("R", 910, 530, 56);
        action(530, "Strike a rival for food", "Or leave the shaded tiles to dodge.");
        sleep(633, true);
        sleep(736, false);

        keycap("Esc", 712, 843, 86, true);
        label(t, "Back to menu", 820, 843, 31, Mint);
        keycap("Space", 1150, 843, 126);
        label(t, "Pause or resume", 1298, 843, 31);
        box(t, 716, 928, 24, 24, Color(255,244,76));
        label(t, "You", 758, 940, 28);
        box(t, 875, 928, 24, 24, Color(255,164,92));
        label(t, "Food", 917, 940, 28);
        home(t, {1085,943}, 17);
        label(t, "Den", 1120, 940, 28);
        keycap("M", 1270, 940, 56);
        label(t, muted ? "Unmute" : "Mute", 1346, 940, 28);
        keycap(screenKey, 1500, 940, 80);
        label(t, "Fullscreen", 1600, 940, 28);
    }
}

void Engine::pageArt(gfx::RenderTarget& t)
{
    backdrop(t);
    // Nestle the cub into the painted den beside the adult.
    gfx::Sprite cub(hero[1], {0,0,64,64});
    cub.setOrigin(32,32);
    cub.setScale(1.7f,1.7f);
    cub.setPosition({427,897});
    t.draw(cub);
    if (page == Page::Intro || page == Page::Help) {
        controls(t);
        return;
    }
    if (page == Page::Menu) {
        box(t, 1110, 170, 660, 738, Ink);
        box(t, 1110, 170, 660, 7, Mint);
        label(t, "Ten winters. Two bears.", 1440, 259, 44, Mint, true);
        const char* names[] = {"Play", "Our changing ice", "How to play", "Credits", lastItem};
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
        std::string title, copy;
        if (page == Page::Story) {
            title = "Our changing ice";
            copy = "The white tiles are places where you can sleep.\n"
                   "The blue ice can melt beneath your paws.\n\n"
                   "Your cub learns the way home by following you.\n"
                   "Each spring the two of you grow stronger.\n"
                   "Each spring less of the route remains.\n\n"
                   "These ten years tell a story about sea ice loss.\n"
                   "The maps are fictional.";
        } else {
            title = "Made together";
            copy = "Programming\nDesmond Delaney  /  Jorge Baptista\n\n"
                   "Art\nIsabelle Rellinghaus\n\n"
                   "Fish   skylerb, O2 The Rescue Assets\n"
                   "Komika Parch   WolfBainX / Apostrophic Labs\n"
                   "Built with C++ and SFML";
        }
        label(t, title, 720, 239, 60, Mint);
        label(t, copy, 720, 540, 33);
        label(t, "Esc   Back to menu", 720, 843, 36, Mint);
    }
    box(t, 1380, 990, 500, 60, Ink);
    label(t, std::string(muted ? "M   Sound off     " : "M   Sound on     ") + screenKey + "   Screen", 1630, 1020, 27, Light, true);
}

void Engine::ending(gfx::RenderTarget& t)
{
    const auto& run = *session;
    const auto& first = world.winters.front();
    const auto& p = run.player;
    bool survived = run.phase == Phase::Survived;
    backdrop(t);
    box(t, 0, 0, 1920, 1080, Color(6,23,48,222));
    const bool early = !survived && run.year == 1;
    const bool missedSleep = run.dark() && run.familyFed() && run.terrain() == Terrain::Snow;
    std::string title = survived ? "You both survived. Your home didn't." :
        early ? "Your first winter together ended early." : "You and your cub reached year " + to_string(run.year) + ".";
    label(t, title, 960, 105, 70, Color::White, true);
    std::string line = survived ? "Your cub remembers the way home. There is no home to return to." :
        run.lostToRival ? "A rival struck you down. Step away before its warning fills." :
        "You ran out of strength. Eat before a long swim.";
    label(t, line, 960, 205, 36, Mint, true);
    if (early) {
        mapArt(t, run.map, {435,310}, 13, false);
        label(t, to_string(run.ticks / Hz) + " seconds", 930, 390, 52, Sun);
        label(t, run.familyFed() ? "You had food for two." : run.cubFed ? "Your cub ate. You still needed food." : "You still needed two meals.", 930, 475, 34);
        const std::string tip = missedSleep ? "Press Q on snow at night." :
            !run.familyFed() ? "Swim over a fish to collect it." :
            run.terrain() != Terrain::Snow ? "Return to white snow early." :
            "Hold Q to rest between threats.";
        label(t, tip, 930, 555, 34, Mint);
        label(t, "The gold house marks your den.", 960, 778, 32, Sun, true);
    } else {
        auto compare = [&](const Tilemap& grid, int year, float x) {
            mapArt(t, grid, {x,294}, 13, false);
            label(t, "Year " + to_string(year) + "   /   " + to_string(grid.snowCount()) + " snow tiles",
                  x+195, 735, 38, Color::White, true);
        };
        compare(first, 1, 396);
        compare(run.map, run.year, 1134);
        std::string memory = "The gold house marks where you began.";
        if (run.wintersHome)
            memory = "You spent " + to_string(run.wintersHome) +
                     (run.wintersHome == 1 ? " winter" : " winters") + " together at your first den.";
        label(t, memory, 960, 806, 32, Sun, true);
    }
    label(t, "Fish caught   " + to_string(p.caught) + "      Rivals defeated   " + to_string(p.fights) +
          "      Level   " + to_string(p.level), 960, 876, 31, Light, true);
    if (survived) label(t, "Enter   Play again       /       Esc   Menu", 960, 992, 43, Mint, true);
    else {
        label(t, "Enter   Retry winter", 550, 992, 40, Mint, true);
        label(t, "1   Start over", 1055, 992, 38, Color::White, true);
        label(t, "Esc   Menu", 1470, 992, 38, Light, true);
    }
}

void Engine::status(gfx::RenderTarget& t)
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
    const bool twilight = run.ticks >= Run::Twilight && !run.dark();
    label(t, run.winterHint(), 35, 85, 23, twilight ? Sun : Color::White);
    bar(360, "Health", p.health, p.maxHealth, Color(251,114,116));
    bar(665, "Stamina", p.stamina, p.maxStamina, Color(255,207,105));
    label(t, "Fish   " + to_string(p.fish), 977, 41, 32);
    const char* meals = run.familyFed() ? "Food for two" : run.cubFed ? "Cub fed / 1 left" : "Need two meals";
    label(t, meals, 977, 83, 25, run.familyFed() ? Mint : Sun);
    label(t, "Level " + to_string(p.level) + (p.level < Goal ? "" : "   Strong"), 1260, 41, 30);
    label(t, "XP   " + to_string(p.xp) + " / " + to_string(p.xpNeed) + "  +" + to_string(p.fish * Player::FishXP), 1260, 83, 25, Light);
    bool wet = run.terrain() == Terrain::Water;
    const auto water = run.carrying() ? "Carrying   -" + to_string(Player::CarryCost) + "/s" :
                                        "Swim   -" + to_string(Player::SwimCost) + "/s";
    label(t, wet ? water : run.terrain() == Terrain::Snow ? "Snow" : "Thin ice",
          1615, 41, 30, run.carrying() ? Color(255,140,110) : wet ? Sun : Mint);
    label(t, muted ? "Space   /   Muted" : "Space   Pause", 1615, 84, 24, Light);
    if (run.phase == Phase::Paused) {
        box(t,0,120,1920,960, Color(5,22,44,106));
        box(t,425,374,1070,404,Ink);
        label(t, "Paused", 960, 468, 70, Mint, true);
        label(t, "WASD  Move    E  Eat    R  Hit    Q  Rest or sleep", 960, 582, 32, Color::White, true);
        label(t, "Space   Continue       /       Esc   Leave run", 960, 693, 37, Mint, true);
        return;
    }
    if (run.phase == Phase::Waking) {
        waking(t);
        return;
    }

    std::string hint = run.notice;
    Color accent = Color::White;
    if (run.carrying() && hint.empty() && run.targetIndex() < 0 && !run.dark() && !twilight) {
        hint = p.stamina <= Run::RestThreshold && p.fish ? "Low stamina   /   E to eat" :
               "Carrying your cub   /   Reach ice or snow";
        accent = Sun;
    }
    if (resting) {
        hint = p.stamina == 0 ? "Resting   /   Using health   /   Release Q" :
               run.atDen() ? "Home together   /   Release Q to wake" : "Resting   /   Release Q to wake";
        accent = Mint;
    } else if (pendingSleep) {
        hint = "Sleep when you reach snow";
    } else if (run.targetIndex() >= 0 && !run.dark() && !p.remaining) {
        hint = "R to strike   /   Move to dodge";
        accent = Sun;
    } else if (hint.empty()) {
        if (p.stamina <= Run::RestThreshold && p.fish) {
            hint = "Low stamina   /   E to eat";
            accent = Sun;
        } else if (run.familyFed() && !run.safeUntilDusk() && !run.dark()) {
            hint = "Too tired to rest   /   Find food";
            accent = Sun;
        } else if (!run.familyFed() && !run.fish.empty()) {
            auto distanceTo = [&](Fish f) { return distance(p.cell(), f.cell); };
            auto food = std::min_element(run.fish.begin(), run.fish.end(),
                [&](Fish a, Fish b) { return distanceTo(a) < distanceTo(b); });
            const Point offset = center(food->cell) - camera.getCenter();
            if (std::abs(offset.x) > 925 || std::abs(offset.y) > 445) {
                hint = "Food   /   " + bearing(p.cell(), food->cell);
                accent = Sun;
            } else if (run.year == 1 && !twilight) {
                hint = run.cubFed ? "Collect your meal" : "Collect food for your cub";
            }
        } else if ((twilight || run.dark()) && run.terrain() != Terrain::Snow && run.familyFed()) {
            hint = "Snow   /   " + bearing(p.cell(),run.nearestSnow());
            accent = Sun;
        } else if (run.dark() && run.familyFed() && run.shelterWillMelt()) {
            hint = "Melting   /   Spring snow " + bearing(p.cell(), run.springSnow());
            accent = Sun;
        } else if (run.familyFed() && run.denOpen() && !run.dark() && !twilight &&
                   !run.atDen() && p.stamina > Run::RestThreshold) {
            hint = "Lead your cub home   /   " + bearing(p.cell(),world.spawns.player);
            if (run.canRest() && run.ticks % (6*Hz) >= 3*Hz)
                hint = "Hold Q to rest here or go home";
            accent = Sun;
        } else if (run.canRest()) {
            hint = run.atDen() ? "Home together   /   Hold Q to rest" :
                   p.stamina == 0 ? "Hold Q to rest   /   Uses health" : "Hold Q to rest until dark";
            accent = Mint;
        } else if (!run.familyFed() && run.year == 1 && run.ticks < 2 * Hz) {
            hint = "Your cub follows your tracks";
        }
    }
    if (hint.empty() && twilight && !run.familyFed()) {
        hint = run.cubFed ? "Dusk is near   /   Find your meal" : "Dusk is near   /   Find two meals";
        accent = Sun;
    }
    if (!hint.empty()) {
        const auto top = camera.getCenter() - camera.getSize()/2.f;
        const bool foodAtTop = std::any_of(run.fish.begin(),run.fish.end(),[&](Fish f) {
            const Point pos = center(f.cell) - top;
            return pos.x > 490 && pos.x < 1430 && pos.y >= 0 && pos.y < 130;
        });
        const float y = p.position().y < top.y + 290 || (foodAtTop && p.position().y < top.y + 800)
                        ? 1010.f : 180.f;
        box(t,528,y-33,864,66,Ink);
        label(t,hint,960,y,31,accent,true);
    }
}

void Engine::waking(gfx::RenderTarget& t)
{
    const auto& run = *session;
    const auto& previous = world.winters[run.year-2];
    const Cell here = run.player.cell();
    const bool moved = run.lastShelter != here;
    box(t,0,120,1920,960,Color(5,22,44,136));
    box(t,236,295,1448,580,Ink);
    mapArt(t,run.map,{304,380},13,false);
    auto point = [](Cell cell) { return Point(310.5f,386.5f) + Point(cell)*13.f; };
    const Point start = point(run.lastShelter), end = point(here);
    if (moved) {
        const gfx::Vertex route[] = {{start,Sun},{end,Mint}};
        t.draw(route,2,gfx::Lines);
        box(t,start.x-5,start.y-5,10,10,Sun);
    }
    box(t,end.x-7,end.y-7,14,14,Ink);
    box(t,end.x-5,end.y-5,10,10,Mint);
    label(t,"Year " + to_string(run.year),775,394,60,Mint);
    const int lost = previous.snowCount() - run.map.snowCount();
    std::string headline = to_string(lost) + " more snow tiles disappeared.";
    const bool sleptHome = run.lastShelter == world.spawns.player;
    if (previous.at(world.spawns.player) == Terrain::Snow &&
        run.map.at(world.spawns.player) == Terrain::Ice)
        headline = "Your den is thin ice. You can't sleep there.";
    else if (previous.at(world.spawns.player) != Terrain::Water &&
        run.map.at(world.spawns.player) == Terrain::Water)
        headline = "Your first den is now open water.";
    label(t,headline,775,508,35,Sun);
    label(t,moved ? "Your shelter melted. You both moved" :
            sleptHome ? "Your cub woke up beside you at home." :
                        "You woke together on the same snow.",775,603,33);
    if (moved) label(t,bearing(run.lastShelter,here) + " to reach snow.",775,657,31);
    else if (run.denOpen()) label(t,"After two meals, look for the gold house.",775,657,29,Sun);
    label(t,"Space   Continue      /      Esc   Leave run",775,790,31,Mint);
}
