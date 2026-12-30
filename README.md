# Can You Survive?

You start beside a patch of white snow. Ten winters from now, will it still be there?

Guide a polar bear through ten handcrafted maps of a changing Arctic. Swim for food, shelter on snow and decide when to stand your ground. A run takes about five to ten minutes. The maps tell a story about sea ice loss over a fictional decade.

![A blue bear and its den beneath the northern lights](docs/menu.png)

[Watch six seconds of gameplay](docs/gameplay.mp4)

![Winter seven with less snow, open water and a rival bear](docs/journey.png)

## Playing on Windows

Extract the entire Windows x64 ZIP and open **can-you-survive.exe**. Keep the maps, graphics and fonts beside it. The old v0.3.0-alpha download needs Visual Studio debug libraries. Use the build instructions below for this version.

Move onto a fish to store it. An orange mark on the map means food. Gold marks your bear. Swimming costs eight times as much stamina as walking. When your stamina is gone, you lose health.

Each winter needs **one meal**. Eat a fish, save one or collect food left by a defeated rival. After 30 seconds the sky darkens. Stop on white snow and hibernate. You regain health and stamina and exchange all stored fish for experience. You can live through all ten winters without a fight. Level 7 is an optional milestone.

| Key | Action |
| --- | --- |
| Arrows or WASD | Choose a menu item or move one tile. Hold to walk. |
| Enter | Select, begin or retry |
| E | Eat a stored fish |
| R | Strike one adjacent rival. Step away before its red warning fills. |
| Q | Hibernate after dark on white snow |
| Space | Pause or continue |
| Esc | Pause, then press again to leave the run. Go back from a menu page. |
| M / F11 | Toggle sound / fullscreen |

## Build and test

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

For a local graphics check with a working OpenGL desktop, build the optional screens target. It writes screenshots to the current directory and reports memory use across two simulated playthroughs on Windows.

```powershell
cmake --build build --config Release --target screens
Push-Location build/bin/Release
../../Release/screens.exe
Pop-Location
```

## Team

A university game by [Desmond Delaney](https://github.com/DesDel) and [Jorge Baptista](https://github.com/jorgebaptista), with art by [Isabelle Rellinghaus](https://www.instagram.com/wandereule.art/). See [credits and asset terms](CREDITS.md) and the [MIT code licence](LICENSE).
