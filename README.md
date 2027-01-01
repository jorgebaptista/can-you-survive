# Can You Survive?

You start beside a patch of white snow. Ten winters from now, will it still be there?

Guide a polar bear and its cub across a changing Arctic. **Story** visits three moments in a fictional decade. Start at Home in year 1, face The Melt in year 5 and see What's Left in year 10. **Survival** takes you through all ten winters with rivals and tougher swims from the start.

![Two bears at their den beneath the northern lights](docs/menu.png)

[Watch the first chapter with sound](docs/gameplay.mp4)

![Winter three offers a short swim or a longer walk to the same shoal](docs/journey.png)

## Playing in a browser

Open the standalone **Can-You-Survive.html** file directly, or click inside the embedded game to focus it. Use a desktop keyboard. Press **F** for fullscreen where allowed. Changing tabs pauses the game. Press **Space** to continue after returning.

## Playing on Windows

Extract the entire Windows x64 ZIP and open **can-you-survive.exe**. Keep the maps, audio, graphics and fonts beside it. The game uses XAudio2 on Windows 10 and 11. The old v0.3.0-alpha download needs Visual Studio debug libraries.

## How to play

1. **Follow the gold corners.** Move onto a fish. Your cub eats the first meal each winter. Look for **Cub fed!**
2. **Get your meal.** In Story, you eat the second fish automatically. Extra fish restore stamina. Once both bears show **Fed**, head back to shelter.
3. **Hold Q at shelter.** In the first chapter of Story, bring the cub back to the gold house. In later chapters and all of Survival, any white snow works. Blue ice can melt. Hold through nightfall to sleep, or release to stop. If it's already night, press Q once.

In **Survival**, you store the second fish. **Ready** means it counts towards winter. Press **E** to recover up to 25 stamina now, or keep it. At 25 stamina or less you eat automatically. **Fed** means your meal still counts even with zero fish left. Stores turn into experience when you sleep.

The sky dims five seconds before nightfall. Daylight lasts 30 seconds. Holding Q passes time six times faster. Stamina still drains and rivals still move. Nearby rivals interrupt rest. Step away or use **R** to strike. In spring you recover health and stamina. If your shelter melts, you move together to snow.

On the minimap, orange marks food and yellow marks your bear. When asked to choose a fish, a short swim and a longer walk lead to the same shoal. Catching either scares the other away. Your cub rides on your back after two tiles' worth of time in water. Swimming costs 10 stamina per second in Story, rising to 12 while carrying. Survival costs 16 and 24 respectively. With no stamina left, you lose health. In the last Story chapter, your cub can swim ahead after you both eat. Follow the cub to snow.

Choosing a mode starts *Two Sets of Tracks*. The music grows quieter each chapter. M toggles music and effects together. Pausing or switching away suspends audio.

| Key | Action |
| --- | --- |
| Arrows or WASD | Choose a menu item or move one tile. Hold to walk. |
| Enter | Select, begin, retry the lost winter, skip the final scene or play again |
| 1 on the loss screen | Start over from the first winter |
| E | Eat a stored fish in Survival |
| R | Strike the marked rival at a cost of two stamina. Leave its shaded tiles before the warning fills. |
| Q | Hold at shelter to rest through dusk and hibernate. Release to stop. |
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
