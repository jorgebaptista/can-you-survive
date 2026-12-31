# Can You Survive?

You start beside a patch of white snow. Ten winters from now, will it still be there?

Guide a polar bear and its cub through ten handcrafted maps of a changing Arctic. Swim for food, shelter on snow and decide when to stand your ground. Allow a few minutes for a run. Resting can shorten the wait for nightfall. The maps tell a story about sea ice loss over a fictional decade.

![Two bears at their den beneath the northern lights](docs/menu.png)

[Watch six seconds of gameplay](docs/gameplay.mp4)

![Winter three offers a short swim or a longer walk to the same shoal](docs/journey.png)

## Playing in a browser

Open the standalone **Can-You-Survive.html** file directly, or click inside the embedded game to focus it. Use a desktop keyboard. Press **F** for fullscreen where allowed. Changing tabs pauses the game. Press **Space** to continue after returning.

## Playing on Windows

Extract the entire Windows x64 ZIP and open **can-you-survive.exe**. Keep the maps, graphics and fonts beside it. The old v0.3.0-alpha download needs Visual Studio debug libraries. Use the build instructions below for this version.

## How to play

Move onto a fish to catch it. Orange marks food on the map. The yellow square follows your bear. The gold house marks your first den. Bring your cub home in the early winters or sleep on any white snow. Your cub follows your tracks. After one second in open water (about two tiles), you carry your cub. Swimming drains 16 stamina per second, rising to 24 while carrying. Step onto ice or snow to let the cub catch up. When your stamina is gone, you lose health.

When **Pick one** appears, two fishing spots share a shoal. Take the short swim or walk the longer route to the water's edge. Catching one fish scares the other away.

Each winter needs **two meals**. Your cub eats the first fish or rival drop automatically. The next meal is yours. Eat a fish for stamina or save it for winter. The sky starts to dim five seconds before nightfall. After 30 seconds, stop on white snow and hibernate. You regain health and stamina and exchange all stored fish for experience. You can live through all ten winters without a fight. Level 7 is an optional milestone.

With food for both bears, stand on white snow and hold **Q** to pass daylight six times faster. Stamina still drains and rivals still move. You can rest while exhausted if you have enough health to last until dusk. Rest stops if you release Q, move, lose focus, face a nearby rival or reach nightfall. Press Q again to sleep. If your shelter melts, the spring map shows where you moved.

| Key | Action |
| --- | --- |
| Arrows or WASD | Choose a menu item or move one tile. Hold to walk. |
| Enter | Select, begin, retry the lost winter, skip the final scene or play again |
| 1 on the loss screen | Start over from the first winter |
| E | Eat a stored fish |
| R | Strike the marked rival at a cost of two stamina. Leave its shaded tiles before the warning fills. |
| Q | Hold to rest on snow in daylight. Press after dark to hibernate. |
| Space | Pause or continue |
| Esc | Pause, then press again to leave the run. Go back from a menu page. |
| M | Toggle sound |
| F in a browser or F11 on Windows | Toggle fullscreen |

Retry restores the start of the winter, including your supplies and the initial fishing and rival positions for the same moves. The checkpoint lasts until you leave the run or close the game.

## Build for the web

Use an [Emscripten SDK](https://emscripten.org/docs/getting_started/downloads.html) shell (tested with 4.0.23), Ninja, CMake 3.24+ and Node.js 22. CMake downloads the same pinned SFML archive for the vector header. Canvas 2D and Web Audio handle graphics and effects. The C++ game rules, maps, fixed simulation clock, menus and HUD are shared with Windows.

```sh
emcmake cmake -S . -B build/web -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/web --parallel 4
ctest --test-dir build/web --output-on-failure
cmake --install build/web --component playable --prefix build/html
node web/offline.mjs build/html build/Can-You-Survive.html
```

Open the single HTML file offline. To try the multi-file version, serve **build/html** over HTTP with the WebAssembly MIME type `application/wasm`. For [itch.io](https://itch.io/docs/creators/html5), ZIP the contents of a fresh **build/html** with `index.html` at the root. Use an HTML game at 960 × 540 with fullscreen enabled. The offline file and Windows build stay separate.

CTest runs the simulation in Node. For the optional browser checks, make `playwright-core` (tested with 1.59.1) available to Node and install its Chromium headless shell. Run `node tests/browser.cjs build/html build/Can-You-Survive.html`. Set `BROWSER=firefox` to test Playwright Firefox instead. The checks use intercepted local files and a 960 × 540 iframe.

## Build for Windows

On 64-bit Windows install Visual Studio 2022 or newer with **Desktop development with C++**, the Windows SDK and CMake 3.24 or newer. The first configure downloads the hash-pinned SFML 2.6.2 sources. No separate SFML install is needed.

From a Developer PowerShell prompt in this checkout, using the Visual Studio generator:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release --parallel 4
ctest --test-dir build -C Release --output-on-failure
cmake --install build --component playable --config Release --prefix stage
pwsh -File tests/package.ps1 -Folder stage
```

The last command needs PowerShell 7. It checks imports, starts the staged game with a different working directory and closes its window. For a portable ZIP, archive the **contents** of a fresh stage directory. Only the game, assets, credits and licence files belong there.

For a local graphics check with a working OpenGL desktop, build the optional screens target. It checks rest, input and retry behavior, writes screenshots to the current directory and reports memory use across two simulated playthroughs on Windows.

```powershell
cmake --build build --config Release --target screens
Push-Location build/bin/Release
../../Release/screens.exe
Pop-Location
```

## Team

A university game by [Desmond Delaney](https://github.com/DesDel) and [Jorge Baptista](https://github.com/jorgebaptista), with art by [Isabelle Rellinghaus](https://www.instagram.com/wandereule.art/). See [credits and asset terms](CREDITS.md) and the [MIT code licence](LICENSE).
