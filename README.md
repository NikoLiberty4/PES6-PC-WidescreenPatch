<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/logo-dark.png">
    <img src="docs/logo.png" width="560" alt="PES 6 Widescreen Patch logo">
  </picture>
</p>

# PES 6 Widescreen Patch (PC)

Pro Evolution Soccer 6 on today's screens: modern resolutions, any aspect ratio, and menus and controls closer to what you expect from a current game. Think of it as PES 6 if it were re-released today as a remaster.

> **In development.** This is an unofficial fan project, not affiliated with or endorsed by KONAMI. You need your own copy of the PC game.

> **No new game content.** Team names, player names, emblems, kits, balls, boots, stadiums and all other 3D models are the ones in your copy of the game. This patch does not change or update any of them. If you want current teams or other content, you need additional mods; see [Compatibility](#compatibility) before you combine them.

## No more settings.exe

The original game can only change its display and controller settings in `settings.exe`, a separate program you have to run before you play. **With this patch you can forget about it:**

| You want to | Original game | With the patch |
|---|---|---|
| Change resolution, full screen or picture quality | Quit, run `settings.exe`, start again | Change it **inside the game**, in [Graphics Settings](#main-menu-graphics-settings) |
| Play on a wide screen | Not available: the picture is stretched | Works by itself |
| Use an Xbox controller | Assign every button in `settings.exe` | **Plug it in and play** |

It also works on a fresh installation where `settings.exe` has never been opened. You only need it to change the keyboard keys, to set up other kinds of controllers, or to change the network port.

- [No more settings.exe](#no-more-settingsexe)
- [Comparison](#comparison)
- [Download](#download)
- [Compatibility](#compatibility)
- [Features](#features)
  - [Display and performance](#display-and-performance)
  - [Controllers](#controllers)
  - [During a match](#during-a-match)
  - [Pause menu](#pause-menu)
  - [Main menu: Graphics Settings](#main-menu-graphics-settings)
  - [Picture settings](#picture-settings)
- [How it works](#how-it-works)
- [How to build](#how-to-build)
- [Credits](#credits)
- [Licence](#licence)

## Comparison

The same screen at 16:9 in three versions: the original look, the widescreen patch, and the patch with the optional High Resolution Assets Pack.

### Main menu

<p align="center">
  <img src="docs/comparisons/main-menu.jpg" width="720" alt="Main menu: Original, Widescreen, and Widescreen with High Resolution Menu Assets">
</p>

### Match settings

<p align="center">
  <img src="docs/comparisons/match-settings.jpg" width="720" alt="Match settings: Original, Widescreen, and Widescreen with High Resolution Menu Assets">
</p>

### Strategy

<p align="center">
  <img src="docs/comparisons/strategy.jpg" width="720" alt="Strategy menu: Original, Widescreen, and Widescreen with High Resolution Menu Assets">
</p>

### Kick-off

<p align="center">
  <img src="docs/comparisons/kick-off.jpg" width="720" alt="Kick-off: Original, Widescreen, and Widescreen with High Resolution Menu Assets">
</p>

### Classic and Modern

The two choices of **Presentation Style**. Modern needs the High Resolution Assets Pack.

<p align="center">
  <img src="docs/comparisons/scoreboard.jpg" width="720" alt="Kick-off with the Classic and the Modern Presentation Style">
</p>

### Button prompts

The prompts follow the controller or keyboard you are using. They also work without the High Resolution Assets Pack, except the PlayStation 3 ones: without it, you see the original yellow PS2 icons. The pictures were taken with it.

<p align="center">
  <img src="docs/comparisons/button-prompts.jpg" width="720" alt="Button prompts: PlayStation 3, Xbox, PlayStation 5, PlayStation 4, Switch Pro and keyboard">
</p>

### Memory use

| | Original game | Widescreen patch | Patch + High Resolution Assets Pack |
|---|---|---|---|
| **Main menu** | 280 MB | 350 MB (+70 MB) | 435 MB (+155 MB) |
| **Kick-off** | 385 MB | 450 MB (+65 MB) | 485 MB (+100 MB) |

The game is a 32-bit program and can use up to 2 GB, so even with everything on, about three quarters stay free. Measured on a Mac with Wine, with the same teams and stadium each time, and rounded to 5 MB. This is the memory of the game's own process. Memory on the graphics card is not included; it grows with the resolution you choose.

## Download

**[Get the ZIPs from the releases page](https://github.com/NikoLiberty4/PES6-PC-WidescreenPatch/releases)**, under **Assets** of the newest version. Choose the one for your system and unpack it into the game folder, where `PES6.exe` is. The remaining steps are in the README inside it.

| | Windows | Mac (Wine) | Linux, Steam Deck (Proton) |
|---|---|---|---|
| **Standalone:** the game without Kitserver | `Standalone_Windows` | `Standalone_Mac` | `Standalone_Linux` |
| **Kitserver:** the game with Kitserver 6 | `Kitserver_Windows` | `Kitserver_Mac` | `Kitserver_Linux` |

The patch itself is the same for every system. The Mac ZIPs add two DLLs that make the game much faster there ([d3d8to9 and DXVK](third_party/README.md)); on Linux, Proton already has its own.

### High Resolution Assets Pack (optional)

Sharp menus, the new font and the Modern Presentation Style are a separate, optional pack, `HDAssets`, which works with all six ZIPs. The HD intro video is an addition to it, `HDIntro`. Neither is part of this repository. More information about the High Resolution Assets: [Evo-Web thread](https://evoweb.uk/threads/ai-assisted-widescreen-patch-for-pc-pes6-work-in-progress.108249/).

If you have the pack, unpack it so that the folder `widescreen6_assets` lies beside `widescreen6_core.dll`: in the game folder for Standalone, in the `kitserver` folder for Kitserver. Without it the game keeps its original look. `HDIntro` goes into the same place.

## Compatibility

> **Compatibility with other PES 6 patches and mods is not guaranteed.** The patch changes the game's code in memory, and so do many other mods, so they can get in each other's way. Keep a copy of your game folder before you combine them.

- **PES6.exe:** the patch checks the game's code first. If your `PES6.exe` is a different version or was changed by another patch, the widescreen changes may not be applied.
- **Mods that replace menu or scoreboard pictures:** some of their pictures may not show, or not fit.

## Features

Features marked 🎨 need the optional [High Resolution Assets Pack](#high-resolution-assets-pack-optional) and the game in English or Spanish.

### Display and performance

- **Any aspect ratio:** 4:3, 16:10, 16:9, and ultrawide 21:9 and 32:9. Menus and HUD keep their correct proportions instead of being stretched.
- 🎨 **Intro video in HD:** 1280x720 at 60 FPS, with `HDIntro` added to the pack. The original video fills a wide screen too, without the pack.
- **Smoother frame pacing:** a new frame limiter replaces the original one, which could cause uneven movement on modern systems. The game still runs at 60 FPS.
- **Pre-match cutscenes at 60 FPS:** the scenes that introduce the match (tunnel, line-ups, warm-up) run at 60 FPS instead of 30, at their original speed. On a slow device, `EntranceScenes60 = 0` in `widescreen6.ini` brings back 30.

### Sound

- **Sound on Mac, Linux and Steam Deck:** menu sounds, kicks, whistles and crowd effects play without extra setup. Under Wine and Proton they are normally missing or delayed. A fix for choppy commentary is included too.

### Controllers

- **Xbox (XInput) controllers work right away**, with [no setup in `settings.exe`](#no-more-settingsexe).
- **PlayStation 4, PlayStation 5 and Switch Pro controllers** have ready-made layouts. These have not been tested on real controllers yet.
- **Button prompts match what you are using:** Xbox, PS4, PS5, Switch or keyboard. With Steam Input, every controller counts as Xbox; you can choose the prompts yourself in `widescreen6.ini`, where you will also find the PS3 ones.
- **Modern menu buttons:** on an Xbox controller, A confirms and B goes back.

### During a match

**Camera**

- **Kick-off:** the camera no longer starts close and zooms out.
- **Goals:** the camera no longer zooms in after a goal.
- **Your goal kicks:** the camera no longer moves down before the kick.
- **CPU corner kicks:** shown with the normal gameplay camera.
- **Penalties in a match:** same camera as in a penalty shoot-out, staying behind the taker.
- **Stadium:** stands and ad boards that the game hides outside its 4:3 picture stay visible. This covers nearly the whole stadium with Broadcasting 1, and part of it with Broadcasting 2 and 3, Close, Normal, Far and Wide.
- **Match entrance:** the stands at the sides stay visible in the stadium views too, and people, walls and boards that would stand in front of the wider picture are left out. The aerial views on clear nights are as in the original.

**HUD**

- **Power gauge** for the CPU as well as the player.
- **With Name Plate off**, smaller gauges appear next to the player, similar to PES 2011: power below, where it stays a little longer after a pass or shot, and stamina above.

  <p align="center">
    <img src="docs/features/power-gauge.gif" width="720" alt="Free kick with Name Plate off: the power gauge at Ronaldinho's feet">
  </p>

- **Two-legged ties:** the aggregate score is shown during the second leg.

**Match length**

- **Match Time** also offers 6, 7, 8, 9, 11, 12, 13 and 14 minutes, besides the original values. With `Timeunlocker.dll` installed, the patch leaves the match time to it, and these extra values are not in the menus.

### Pause menu

**Player Settings**

- **Cursor Display** has a new value, **Empty**, which hides the text above the cursor.

**Camera Type**

- **Camera Zoom** and **Camera Height** can be set for each camera. The Vertical cameras have zoom only.

<p align="center">
  <img src="docs/features/camera-zoom-height.gif" width="720" alt="Changing Camera Zoom and Camera Height in the pause menu, with the match behind it">
</p>

**Screen Settings**

| Setting | What is new |
|---|---|
| Radar | Can be set to **Off** |
| Stamina Gauge | **On - Player and CPU** also shows the stamina of CPU players |
| Ball Marker | Shows or hides the yellow mark where a high ball comes down |
| CPU Player Name | Shows or hides the name of the CPU's active player |
| Gameplay UI Scale | Size of the HUD and pause menu during a match, from 50% to 100% (default) |

<p align="center">
  <img src="docs/features/ui-scale.gif" width="720" alt="Changing Gameplay UI Scale between 100% and 50%: the HUD and the pause menu change size">
</p>

A new second page has **Presentation Style** and the [picture settings](#picture-settings).

**Presentation Style**

| Style | Look |
|---|---|
| **Classic** (default) | The standard PES 6 presentation |
| 🎨 **Modern** | Similar to later PES games. Score and clock share one board at the top left, name plates show the shirt number instead of the position, and scenes freeze and dissolve into the next one instead of fading to black |

### Main menu: Graphics Settings

A new page under **Options** that replaces `settings.exe` for display settings, and adds many it never had:

| Setting | Values |
|---|---|
| Window Mode | Windowed, Borderless, Fullscreen |
| Resolution | The sizes of your screen, plus common 16:9, 16:10, 21:9 and 32:9 sizes |
| Resolution Scale | 25% (faster) to 400% (sharper) |
| VSync | On, Off |
| Rendering Quality | Low, Medium, High, Max. Max always uses the most detailed player models and shows the 3D crowd with every camera |
| Anisotropic Filtering | Off, 2x, 4x, 8x, 16x |
| 🎨 High Resolution Menu Assets | On, Off |
| Skip Intro | Skips the KONAMI and JFA logos and the intro video |
| Skip Gameplay Demo | The start screen waits for a button instead of starting a demo match |

The second page has **Presentation Style** and the [picture settings](#picture-settings), as in the pause menu.

**OK** saves your changes. **Back** asks before it discards them. **Default** (Square on a PlayStation controller, X on an Xbox one) sets both pages back to the values of a new installation.

### Picture settings

On the second page of both Graphics Settings and the pause menu's Screen Settings:

| Setting | What it does |
|---|---|
| Brightness, Contrast, Saturation | Sliders |
| Hue | Slider from cooler to warmer colours |
| CRT Mode | The look of an old television: Off, Flat, Curved |
| Colour Blindness Mode | Off, Deuteranopia, Tritanopia, Achromatopsia |
| 🎨 Bold Text | A bolder version of the new font |

<p align="center">
  <img src="docs/features/colour-blindness-mode.gif" width="720" alt="Changing Colour Blindness Mode in the pause menu: Off, Deuteranopia, Tritanopia and Achromatopsia change the colours of the whole picture">
</p>

## How it works

The patch never changes `PES6.exe` or the archives in the `dat` folder. It is a pair of DLLs that the game loads at start, and it changes the game only in memory, while it runs. The patch's settings are saved in `widescreen6.ini`. Resolution, full screen and rendering quality are settings the game already has, so they go into its own `settings.dat`.

```mermaid
flowchart LR
    G["PES6.exe"] -->|"draws through"| L["Loader<br>d3d8.dll or widescreen6.dll"]
    L -->|"passes the picture on"| D["Direct3D 8"]
    L -->|"loads and calls"| C["Core<br>widescreen6_core.dll"]
    C -->|"changes code and values in memory"| G
```

- **The loader** gets the patch into the game. PES 6 draws with Direct3D 8, so the standalone version is a `d3d8.dll` beside `PES6.exe`: Windows loads it first, and it passes the calls on to the real one. With Kitserver, the loader is a module, `widescreen6.dll`, that redirects the same Direct3D start-up call. It also sets the window mode and resolution scale, and can replace the game's sound effects engine, which does not work well on Wine and Proton.
- **The core** holds the widescreen, HUD, camera and menu features. Because it is separate, a debug switch can let the loader swap in a new version while the game is running, which makes development much faster.

### How it changes the game

1. **It replaces small pieces of the game's code.** The core has a list of about 150 places in `PES6.exe`, each with the bytes expected there and the new ones. Some only change a value or skip a step; most make the game call a function of the patch and then carry on. The bytes are checked first: if the main list does not match, as with a different version of `PES6.exe`, none of it is applied.
2. **It steps in between the game and Direct3D.** Drawing calls pass through the patch, which can move, resize, replace or leave out a piece. It recognises a piece by the game code that drew it, its position or its picture. This is how the HUD and menus keep their shape and get sharper pictures. The picture settings and CRT Mode are applied to the finished frame.
3. **It reads and writes the game's own data.** For example, it scales the game's table of camera heights, and calls the game's own functions to play menu sounds.

**Example, widescreen:** the game builds its 3D view for a 4:3 screen. Right after that, the patch narrows the horizontal scale to match your screen, so you see more of the pitch at the sides and nothing is stretched. 2D pieces are narrowed by the same amount and then placed where they belong, such as the edges of the screen.

**Example, sharpness:** the game never draws straight to the screen. It draws each frame, match and menus alike, onto a hidden canvas, and then stretches that canvas over the screen. PES 6 only uses a few fixed canvas sizes, 2048x1024 at most, so at 1920x1080 some detail is always lost or blurred. With High Resolution Menu Assets on, the patch makes the canvas exactly the size of the picture on your screen: Resolution multiplied by Resolution Scale.

| Resolution | Resolution Scale | Canvas |
|---|---|---|
| 1280x720 | 100% | 1280x720 |
| 1920x1080 | 100% | 1920x1080 |
| 1920x1080 | 200% | 3840x2160 |
| 3840x2160 | 100% | 3840x2160 |

This works in every window mode. In Fullscreen the picture sent to the screen keeps the screen's own size, and only the canvas follows the scale. With High Resolution Menu Assets off, or Rendering Quality below High, the game keeps its own canvas sizes, and Resolution Scale has no effect in Fullscreen.

At 100%, each pixel is drawn once, at its final size. Letters and icons stay sharp, and the graphics chip does no more work than the resolution needs, which matters most on handhelds.

### How it was made

The game's source code is not public, so the patch was made by studying the program itself: disassembling `PES6.exe`, and logging every drawing call of a frame together with the address of the game code that made it. That shows which routine draws what, and where to step in. Each change was then tried in the running game.

The [source guide](docs/README.md) has the details. If you want to start a project of your own, the [list of memory addresses](docs/addresses.md) shows where the clock, scoreboard, name plates, menus and other elements are.

## How to build

You need:

- the 32-bit MinGW-w64 compiler, `i686-w64-mingw32-gcc`
- `zsh`, and `zip` and `perl` for the release ZIPs

| System | Install them with |
|---|---|
| macOS | `brew install mingw-w64` |
| Debian, Ubuntu, or WSL on Windows | `sudo apt install gcc-mingw-w64-i686 zsh zip perl` |

So far it has only been built on macOS.

```sh
src/ws6/build.sh      # the three DLLs, into build
tools/release.sh      # the six ZIPs, into release
```

**Optional, before you build:** `tools/extract_match.py "<game folder>"` takes PES 6's own match pictures out of your unmodified copy of the game and puts them into the core. Without them the patch works, but if a mod has replaced the match pictures, its scoreboard stays, and Classic and Modern are not available. A core built with them contains KONAMI's data.

How to install your build, and how to change the code: [source guide](docs/README.md#build-install-test).

## Credits

- **KONAMI:** original PC game and Xbox 360 assets
- **juce:** Kitserver
- **Claude:** code generation, testing and asset upscaling
- **Gemini Nano Banana:** asset upscaling
- **Patrick Mours:** [d3d8to9](https://github.com/crosire/d3d8to9), in the Mac ZIPs in a modified version
- **Philip Rebohle, Joshua Ashton and the Sikarugir project:** [DXVK](https://github.com/doitsujin/dxvk) and its Mac build, in the Mac ZIPs
- **B. Jackowski and J. M. Nowacki (GUST):** [TeX Gyre Heros](https://ctan.org/pkg/tex-gyre-heros) font, used here in a modified version

## Licence

The patch's own code and documentation are under the [MIT licence](LICENSE): you may use, change and share them, also in your own projects, as long as you keep the copyright notice.

It does not cover the work of others:

- **The game** and everything taken or redrawn from it, such as the pictures in the screenshots, in the high resolution assets and in the ready-made core. They belong to KONAMI and the other owners.
- **d3d8to9 and DXVK**, in `third_party` and the Mac ZIPs. They have their own licences, included beside them.
- **The TeX Gyre Heros font** in the high resolution assets, under the GUST Font License.

Pro Evolution Soccer is a trademark of KONAMI. All other trademarks belong to their owners.

---

For developers: [source guide](docs/README.md), [memory addresses](docs/addresses.md).
