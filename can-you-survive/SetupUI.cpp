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
    auto distance = [](int n) {
        return to_string(std::abs(n)) + (std::abs(n) == 1 ? " tile" : " tiles");
    };
    if (d.x) result = (d.x < 0 ? "Left " : "Right ") + distance(d.x);
    if (d.y) {
        if (d.x) result += "   /   ";
        result += (d.y < 0 ? "Up " : "Down ") + (d.x ? to_string(std::abs(d.y)) : distance(d.y));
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
    auto sleep = [&](float y, bool home) {
        label(t, "Hold", 802, y, 29, Mint);
        keycap("Q", 910, y, 56);
        action(y, home ? "Sleep at the gold house" : "Sleep on white snow",
               "Keep holding until spring. Release to stop.");
    };

    box(t, 712, 264, 1086, 2, divider);
    box(t, 712, 791, 1086, 2, divider);
    if (intro) {
        const bool story = mode == Mode::Story;
        label(t, story ? "Chapter 1 of 3    /    Home" : "Survival    /    Ten winters", 712, 216, 32, Sun);
        movement(347);
        action(347, "Move onto two fish", story ? "Your cub eats first. You eat next." :
                                                "Your cub eats first. You keep the second.");
        gfx::Sprite fish(food[1]);
        fish.setScale(3.2f,3.2f);
        fish.setPosition(1720,290);
        t.draw(fish);
        if (story) {
            home(t, {933,519}, 26);
            action(519, "Bring your cub home", "Follow the marker back to your den.");
        } else {
            keycap("E", 910, 519, 56);
            action(519, "Eat for stamina  (optional)", "A stored fish counts as your meal.");
        }
        sleep(688, story);
        keycap("Enter", 712, 843, 126, true);
        label(t, "Begin", 860, 843, 32, Mint);
        keycap("Esc", 1150, 843, 86);
        label(t, "Back", 1258, 843, 32);
        gfx::Sprite little(hero[3], {0,0,64,64});
        little.setOrigin(32,32);
        little.setPosition({742,940});
        t.draw(little);
        label(t, story ? "You both eat automatically. Extra fish restore stamina." :
                         "Keep away from rivals or press R to strike.", 786, 940, 31, Sun);
    } else {
        label(t, "Story   /   Your cub eats first. You eat next automatically.", 712, 218, 29, Sun);
        movement(324);
        action(324, "Walk or swim", "Arrows work too. Move onto fish to catch them.");
        keycap("E", 910, 427, 56);
        action(427, "Survival only   /   Eat a stored fish", "You eat automatically at 25 stamina or less.");
        keycap("R", 910, 530, 56);
        action(530, "Strike a rival", "Or leave the shaded tiles to dodge.");
        sleep(633, false);
        home(t, {933,737}, 21);
        action(736, "Story   /   Sleep at home in chapter 1", "After the den melts, any white snow works.");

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
        box(t, 1040, 136, 800, 788, Ink);
        box(t, 1040, 136, 800, 7, Mint);
        label(t, "Two bears. One home.", 1440, 219, 47, Mint, true);
        const char* names[] = {"Story", "Survival", "How to play", "Our changing ice", "Credits", lastItem};
        for (int i = 0; i < MenuItems; ++i) {
            const float y = MenuFirst + i * MenuStep;
            const bool active = i == selection;
            if (active) box(t,1080,y-37,720,74,Mint);
            label(t, to_string(i+1), 1108, y, 33, active ? Ink : Mint);
            label(t, names[i], 1182, y, 40, active ? Ink : Color::White);
            if (i < 2) label(t, i ? "10 winters" : "3 chapters", 1650, y, 28, active ? Ink : Light, true);
        }
        label(t, "Arrows   Move     Enter   Select", 1440, 855, 31, Light, true);
    } else {
        box(t, 660, 145, 1200, 775, Ink);
        box(t, 660, 145, 1200, 7, Mint);
        std::string title, copy;
        if (page == Page::Story) {
            title = "Our changing ice";
            copy = "Your den stands on white snow.\n"
                   "The blue ice can melt beneath your paws.\n\n"
                   "Your cub learns the way home by following you.\n"
                   "Each spring the two of you grow stronger.\n"
                   "Each spring less of the route remains.\n\n"
                   "These ten years tell a story about sea ice loss.\n"
                   "The maps are fictional.";
        } else {
            title = "Made together";
            copy = "Programming    Desmond Delaney  /  Jorge Baptista\n"
                   "Art    Isabelle Rellinghaus\n"
                   "Fish    skylerb, O2 The Rescue Assets\n"
                   "Komika Parch    WolfBainX / Apostrophic Labs\n\n"
                   "Sound    IgnasD, Peludo, Tito and StarNinjas\n"
                   "Music    Two Sets of Tracks, made with OpenAI Sound\n\n"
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
    const bool missedSleep = run.dark() && run.familyFed() && run.shelter(p.cell());
    std::string title = survived ? "You both survived. Your home didn't." :
        early ? "Your first winter together ended early." : "You and your cub reached year " + to_string(run.year) + ".";
    label(t, title, 960, 105, 70, Color::White, true);
    std::string line = survived ? "Your cub remembers the way home. There is no home to return to." :
        run.lostToRival ? "A rival struck you down. Step away before its warning fills." :
        run.story() ? "You ran out of strength. Shorter swims save stamina." :
                      "You ran out of strength. Eat before a long swim.";
    label(t, line, 960, 205, 36, Mint, true);
    if (run.story() && !survived) {
        mapArt(t, run.map, {435,310}, 13, false);
        label(t, "Chapter " + to_string(run.chapter()) + " / 3", 930, 390, 48, Sun);
        label(t, run.familyFed() ? "You both ate." : run.cubFed ? "Only your cub ate." : "You both needed food.", 930, 475, 34);
        const char* tip = !run.cubFed ? "Move onto two fish. Your cub eats first." :
            !run.familyFed() ? "Move onto a second fish to eat." :
            run.shelter(p.cell()) ? "Hold Q to hibernate." :
            run.needsDen() ? "Return to the gold house and hold Q." :
            run.chapter() == 3 ? "Follow your cub to white snow." : "Hold Q on any white snow.";
        label(t, tip, 930, 555, 32, Mint);
    } else if (early) {
        mapArt(t, run.map, {435,310}, 13, false);
        label(t, to_string(run.ticks / Hz) + " seconds", 930, 390, 52, Sun);
        label(t, run.familyFed() ? "You had food for two." : run.cubFed ? "Your cub ate. You still needed food." : "You still needed two meals.", 930, 475, 34);
        const std::string tip = missedSleep ? "Hold Q to hibernate." :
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
        if (!run.story()) {
            std::string memory = "The gold house marks where you began.";
            if (run.wintersHome)
                memory = "You spent " + to_string(run.wintersHome) +
                         (run.wintersHome == 1 ? " winter" : " winters") + " together at your first den.";
            label(t, memory, 960, 806, 32, Sun, true);
        }
    }
    if (!run.story())
        label(t, "Fish caught   " + to_string(p.caught) + "      Rivals defeated   " + to_string(p.fights) +
              "      Level   " + to_string(p.level), 960, 876, 31, Light, true);
    if (survived) label(t, "Enter   Play again       /       Esc   Menu", 960, 992, 43, Mint, true);
    else {
        label(t, run.story() ? "Enter   Retry chapter" : "Enter   Retry winter", 550, 992, 40, Mint, true);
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
    const auto heading = run.story() ? "Chapter " + to_string(run.chapter()) + " / 3" :
                                      "Year " + to_string(run.year) + " / 10";
    label(t, heading, 30, 37, 32, Mint);
    label(t, run.dark() ? "Night" : run.winterHint(), 30, 82, 27, run.ticks >= Run::Twilight ? Sun : Light);
    bar(315, "Health", p.health, p.maxHealth, Color(251,114,116));
    bar(607, "Stamina", p.stamina, p.maxStamina, Color(255,207,105));

    auto meal = [&](float x, const char* who, const char* state, bool ready) {
        label(t, who, x, 34, 26, Light);
        label(t, state, x, 81, 31, ready ? Mint : Sun);
    };
    meal(run.story() ? 1010 : 917, "Cub", run.cubFed ? "Fed" : "Hungry", run.cubFed);
    if (run.story()) {
        meal(1300, "You", p.meals ? "Fed" : "Hungry", p.meals > 0);
    } else {
        meal(1115, "You", p.meals ? "Fed" : p.fish ? "Ready" : "Hungry", p.fed());
        gfx::Sprite fish(food[1]);
        fish.setScale(2.4f,2.4f);
        fish.setPosition(1310,14);
        t.draw(fish);
        label(t,"Stored   " + to_string(p.fish),1373,37,29);
        label(t,p.fish ? "E   Eat for stamina" : p.meals ? "Meal eaten" : run.cubFed ? "Cub ate first" : "No fish yet",1318,82,24,p.fish ? Mint : Light);
    }
    const bool wet = run.terrain() == Terrain::Water;
    const auto water = std::string(run.carrying() ? "Carrying  -" : "Swim  -") + to_string(run.swimCost()) + "/s";
    label(t, wet ? water : run.terrain() == Terrain::Snow ? "Snow" : "Thin ice",
          1620, 37, 29, wet ? Sun : Mint);
    label(t, muted ? "Space   /   Muted" : "Space   Pause", 1620, 82, 25, Light);
    if (run.phase == Phase::Paused) {
        box(t,0,120,1920,960, Color(5,22,44,106));
        box(t,425,374,1070,404,Ink);
        label(t, "Paused", 960, 443, 60, Mint, true);
        if (run.story()) {
            label(t, "Your cub eats first. Extra fish restore stamina.", 960, 517, 30, Light, true);
            label(t, run.needsDen() ? "WASD  Move    Hold Q at the gold house" :
                                      "WASD  Move    R  Strike    Hold Q on snow", 960, 582, 32, Color::White, true);
        } else {
            label(t, "Level " + to_string(p.level) + "    /    XP " + to_string(p.xp) + " of " + to_string(p.xpNeed),
                  960, 517, 27, Light, true);
            label(t, "WASD  Move    E  Eat    R  Hit    Hold Q  Sleep", 960, 582, 32, Color::White, true);
        }
        label(t, "Space   Continue       /       Esc   Leave run", 960, 693, 37, Mint, true);
        return;
    }
    if (run.phase == Phase::Waking) {
        waking(t);
        return;
    }

    // The objective stays visible while catch feedback and danger warnings change.
    const auto here = p.cell();
    const auto goal = run.destination();
    std::string task;
    Color accent = Color::White;
    if (resting) {
        task = "Keep holding Q to sleep";
        accent = Mint;
    } else if (pendingSleep) {
        task = "Arriving at shelter";
    } else if (run.needsExtraFish()) {
        task = "Catch a fish for stamina";
        if (goal != here) task += "   /   " + bearing(here,goal);
        accent = Sun;
    } else if (!run.familyFed()) {
        task = run.cubFed ? "Catch your meal" : "Feed your cub";
        if (run.choosingFish()) task = "Choose one fish for your cub";
        else if (run.fish.empty()) task = wet ? "Leave the water while you wait" : "Watch for a fish";
        else if (goal != here) task += "   /   " + bearing(here,goal);
    } else if (!run.shelter(here)) {
        task = run.needsDen() ? "Return to the gold house" :
               run.cubLeads() ? "Follow your cub" : "Reach white snow";
        const auto next = run.cubLeads() ? run.guideStep() : goal;
        if (here != next) task += "   /   " + bearing(here,next);
        accent = Sun;
    } else if (!run.dark() && run.targetIndex() >= 0) {
        task = "Move away or press R to strike";
        accent = Sun;
    } else if (!run.dark() && !run.safeUntilDusk()) {
        task = !run.story() && p.fish ? "Press E for stamina" : "Find more food to survive until dark";
    } else {
        task = run.dark() ? "Q   Hibernate now" : "Hold Q to hibernate";
        accent = Mint;
    }

    std::string feedback = run.mealNotice.empty() ? run.notice : run.mealNotice;
    if (resting) feedback = p.stamina ? "Release to stop" : "Using health   /   Release to stop";
    else if (feedback.empty()) {
        if (run.targetIndex() >= 0 && (!run.familyFed() || !run.shelter(here))) feedback = "R   Strike or move away";
        else if (run.needsExtraFish()) feedback = "You need more stamina to last until night.";
        else if (run.carrying()) feedback = "Carrying your cub costs extra stamina";
        else if (!run.story() && run.familyFed() && p.fish && !p.meals) feedback = "Your meal is stored. Auto-eat at 25 stamina.";
        else if (!run.story() && run.familyFed() && run.shelterWillMelt()) feedback = "Safe tonight. This snow melts in spring.";
        else if (run.cubLeads() && !run.shelter(here))
            feedback = "Your cub knows the way to white snow.";
        else if (run.familyFed()) feedback = "Both fed for winter";
        else if (run.fish.empty()) feedback = run.cubFed ? "One more meal for you" : "Two meals needed";
        else if (run.story() && run.cubFed) feedback = "Move onto the next fish to eat.";
        else feedback = run.cubFed ? "Move onto food to secure your meal" : "Move onto the marked food. Your cub eats first.";
    }
    const auto top = camera.getCenter() - camera.getSize()/2.f;
    const int age = Run::MealTime - run.mealTicks;
    if (!run.mealPopup.empty() && age < Hz && run.targetIndex() < 0) {
        // Keep the result beside the action without covering the next target.
        const Point pos = p.position() - top;
        const float x = std::clamp(pos.x,130.f,1790.f);
        const float rise = 24.f * age / Hz;
        const bool below = pos.y < 140 || (pos.y < 810 && goal.y < here.y);
        const float line = 120 + pos.y + (below ? 112 : -82) - rise;
        box(t,x-121,line-26,242,52,Ink);
        label(t,run.mealPopup,x,line,29,Mint,true);
    }
    const float y = p.position().y < top.y + 250 ||
        (center(goal).y < top.y + 190 && p.position().y < top.y + 700) ? 990.f : 207.f;
    box(t,422,y-64,1076,128,Ink);
    label(t,task,960,y-22,task.size() > 44 ? 30 : 34,accent,true);
    label(t,feedback,960,y+27,28,run.mealNotice.empty() ? Light : Mint,true);
    if (resting) box(t,422,y+59,1076.f*run.ticks/Run::Dusk,5,Mint);
}

void Engine::waking(gfx::RenderTarget& t)
{
    const auto& run = *session;
    const auto& previous = world.winters[run.previousYear()-1];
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
    const auto title = run.story() ? (run.year == 5 ? "2    The Melt" : "3    What's Left") :
                                     "Year " + to_string(run.year);
    label(t,title,775,382,55,Mint);
    if (run.story()) {
        label(t,"Year " + to_string(run.year) + "   /   " + to_string(run.map.snowCount()) + " snow tiles left",775,459,29,Light);
        label(t,run.year == 5 ? "Thin ice covers your old den." : "Your first den is open water.",775,539,36,Sun);
        label(t,run.year == 5 ? "Swim with your cub or walk to save stamina." :
                                "Find two meals. Then follow your cub.",775,619,32);
        label(t,"Hold Q on any white snow to sleep.",775,678,32,Mint);
        label(t,"Space   Continue      /      Esc   Leave run",775,790,31,Mint);
        return;
    }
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
