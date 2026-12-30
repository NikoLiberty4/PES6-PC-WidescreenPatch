# PES6 PC widescreen patch: source guide

For someone who reads C but has not worked on this patch before.

> **No game files are included.** You can build and use the patch without them; [one optional file](assets.md#pes-6s-own-match-pictures) comes from your own copy of the game. Its redrawn pictures are in a repository of their own, PES6-PC-WidescreenPatch-HDAssets, which is not published: see [assets.md](assets.md).

- [menus.md](menus.md): add a menu entry or a settings row, with tested examples
- [positions.md](positions.md): move or resize something on screen
- [addresses.md](addresses.md): the memory addresses of the clock, scoreboard, name plates, menus and more, also for projects of your own
- [Translations](menus.md#translations): where the texts are, in six languages
- [assets.md](assets.md): the pictures and fonts, in the separate, unpublished repository PES6-PC-WidescreenPatch-HDAssets

Line numbers move all the time, so these pages name functions and tables. Search for them in `ws6.c`.

## How it works

The patch never changes `PES6.exe` on disk. Three DLLs do the work while the game runs:

| DLL | Built from | Job | When a new build is used |
|---|---|---|---|
| Loader: `d3d8.dll` (standalone) or `widescreen6.dll` (Kitserver module) | `loader.c`, `dmx.c` (sound) | Creates the Direct3D device, sets the window and render size, loads the core | Next game start |
| Core: `widescreen6_core.dll` | `ws6.c`, `translations.h` | All the logic: widescreen, HUD, menus | Next game start; with `LiveReload`, about a second after the file changes |
| Not a DLL: the folder `widescreen6_assets` | PES6-PC-WidescreenPatch-HDAssets | Redrawn pictures and the custom font, as plain files; [optional](assets.md) | When the core is loaded again, or at the next game start |

Nearly every change you will want to make is in the core. It changes the game in three ways:

1. **Code patches.** `patches[]` lists an address, the bytes expected there and the new bytes. `opatches[]` is the same for patches an option can switch on and off. The expected bytes are checked first: if one place in a list differs, nothing in that list is applied and the log says so.
2. **Drawing.** Each 2D piece the game draws passes through `h_DrawPrimitiveUP`, then `dpup_inner`, where it can be moved, scaled, replaced or left out.
3. **Calling the game.** Lines such as `((void (__cdecl *)(DWORD))0x009B8980)(0x8400F803)` call a function inside `PES6.exe` by address. That one plays a menu sound.

### The canvas

The game draws the whole frame, 3D and 2D, into a render target (the canvas), then stretches it over the back buffer. Left alone, it picks one of a few fixed sizes from Rendering Quality and Resolution: 1024x1024 or 2048x1024 at High.

`gpic_tick`, called once per frame from `h_Present`, asks for exactly Resolution x Resolution Scale instead.

- **Windowed and Borderless:** the loader has already scaled the back buffer (`rs_scale`), so the canvas takes the back buffer's size.
- **Fullscreen:** the back buffer has to be a mode of the screen, so the loader leaves it alone and `gpic_tick` scales the canvas only.

- **How:** it writes the wanted size to `0x011631F8` (width) and `0x011631FC` (height). The game sees the change at the start of the next frame (`875330`) and makes the canvas and its depth buffer again. Any size works, not only powers of two.
- **When not:** the game keeps its own size with High Resolution Menu Assets off, with Rendering Quality below High, or if the graphics card runs out of memory. A back buffer larger than the card's biggest texture gets the largest canvas of the same shape.
- **In your code:** the current size is at `0x00F83FE0` (`RT_W`) and `0x00F83FE4`. It can be anything, so never compare with fixed pixels: work in fractions of the canvas. `HUD_BIG` is true above 1200 lines and picks the 4x sheets instead of the 2x ones.
- **Do not make it larger than Resolution x Resolution Scale.** Until 2026-12-29 it was 4096x2048 from 900 lines up. That is four times the pixels of 1080p: on a handheld the graphics chip went from about 33% to 70%, for no visible gain in the HUD or menus. For smoother edges, players can raise Resolution Scale.

To check it, look for `PICTURE` in the log: `PICTURE 1024x1024 -> 1920x1080 (back buffer 1920x1080)`.

## Files in `src/ws6`

| File | Contents |
|---|---|
| `ws6.c` | The core. Sections start with `/* ---- Title ----` |
| `loader.c` | The loader |
| `dmx.c` | Sound effects replacement |
| `translations.h` | Every text the patch adds, in six languages |
| `assets.h` | The list of pictures and fonts in `widescreen6_assets` |
| `match_orig.bin` | PES 6's own match pictures, built into the core; not in the repository, `tools/extract_match.py` makes it from your copy of the game: see [assets.md](assets.md#pes-6s-own-match-pictures) |
| `ws6api.h` | What loader and core share |
| `version.h` | Patch name and version shown on the start screen |
| `title_font.h`, `cond_icons.h`, `upscale.h` | Generated letter and icon data, picture enlarging |
| `build.sh` | Builds everything into `build` |

## Build, install, test

```sh
src/ws6/build.sh      # build the three DLLs into build
tools/release.sh      # the release ZIPs from the last build: Standalone and Kitserver, each for Windows, Mac and Linux
```

The compiler is `i686-w64-mingw32-gcc`; the scripts need zsh. To install, copy the files from `build`:

| Version | Files | Where to |
|---|---|---|
| Standalone | `d3d8.dll`, `widescreen6_core.dll` | The game folder, beside `PES6.exe` |
| Kitserver | `widescreen6.dll`, `widescreen6_core.dll` | The `kitserver` folder, with `widescreen6.dll` listed last in `kload.cfg` |

`tools/local` is for install scripts of your own: Git ignores it.

The new build is used at the next game start. To have a running game pick up a new core by itself, set `LiveReload = 1` under `[Debug]` in `widescreen6.ini` and start the game again. It has these limits:

- **For development only.** The core then runs from a copy in `%TEMP%`, which any program can write to. Without the switch it is loaded from the patch's own folder.
- **Never install while a match is loading.** It has crashed the game.
- The reload waits while a settings page is open. Close the page to see your change.
- Changes to `loader.c`, `dmx.c` or `ws6api.h` need the loaders and the core together, and a game restart.

If something looks wrong, open the log first: `widescreen6.log`, in the game folder. Write to it with `lg("MYROW value %d\n", v);`. Drawing code runs hundreds of times per frame, so limit logging there:

```c
static int nl;
if (nl++ < 20) lg("MYPIECE x %.1f y %.1f\n", x0, y0);
```

## Add an option to the ini

Most new rows need one. The existing `BallMarker` shows every step:

1. Add a field to the `opt` struct: `int ball_marker;`
2. Add the key and a comment to `ini_default[]`, the text of a new ini. Lines end in `\r\n`. The comment says what the setting does, its values and `(default …)`, and contains no `=`: Wine would take the line for a key and respace it. Raise `INI_VERSION` and the `IniVersion` line at the end of the text, so that existing files get the new line too (`ini_migrate()` writes them again with the user's values).
3. Read it in `ini_load()`: `opt.ball_marker = GetPrivateProfileIntA(S_HUD, "BallMarker", 1, ini_path) != 0;` The `1` is used when an older ini lacks the key.
4. Use `opt.ball_marker` where it matters.
5. When a menu changes it: `ini_put(S_HUD, "BallMarker", opt.ball_marker);` then `ini_changed();`, so that the patch does not treat its own write as an edit by the user.

`S_GFX`, `S_HUD` and `S_MENUS` are the section names. The others are written out:

| Section | Holds |
|---|---|
| `[Widescreen]` | the wide picture itself |
| `[Graphics]`, `[CRT]` | display, quality, colours; the CRT effect |
| `[HUD]` | what a match shows on the screen |
| `[Camera]`, `[CameraZoom]`, `[CameraHeight]` | camera moves; the levels per camera type |
| `[Match]`, `[Menus]` | match length, 60 FPS entrance scenes; menu pages and the Edit mode model |
| `[Assets]`, `[Font]`, `[Textures]` | sharp pictures of the patch; its font; the user's own pictures |
| `[Controller]`, `[Sound]`, `[Startup]` | as named |
| `[Experimental]` | unfinished options, all off |
| `[Debug]` | log and test switches, `UnlockShop`, `FreezeFrame`, `IniVersion` |

To move or rename a key, add a line to `ini_moved[]` (key, old section, new section, new key or 0; section `"-"` drops it) and raise the version.

## Debug switches

Put these under `[Debug]` in `widescreen6.ini`. They work while the game runs unless noted.

| Key | Effect |
|---|---|
| `Log = 1` or `2` | 1: start-up information. 2: also captures of what a frame draws |
| `Shot = n` | Each time `n` changes: takes a screenshot and logs every 2D piece of that frame (see [positions.md](positions.md#find-out-what-draws-an-element)) |
| `MenuKey = N*100+button` | Presses a menu button, even with the window behind others. Raise `N` each time. Buttons: 3 Start, 4 up, 5 right, 6 down, 7 left, 10 L1, 11 R1, 12 back, 14 confirm |
| `Language = FR` | Shows the patch's own texts in EN, FR, DE, IT, ES or PL, whatever the game's language. Reopen the page to see it |
| `MenuMap = 1` | Logs which game routine handles each menu press |
| `TextLog = 1` | Logs each new text the game shows |
| `ShowAllHud = 1` | Shows every HUD piece, including hidden ones |
| `ShowInfo = 1` | Shows resolution, render scale and window mode on screen |
| `LiveReload = 1` | Loads a new `widescreen6_core.dll` while the game runs. Read at game start; for development only (see [Build, install, test](#build-install-test)) |
| `FreezeFrame = 1` | F9 or L3 + R3 stops the whole game and starts it again; F10 lets one frame through |
| `UnlockShop = 1` | Every PES Shop item counts as unlocked; the save is not changed |
| `ShowInput = 1` | Shows controller input on screen |

## Traps

- **Encoding.** `ws6.c` is UTF-8 with Windows line endings; `translations.h` is UTF-8 too. In VS Code, check that the status bar says `UTF-8` and `CRLF` before saving `ws6.c`.
- **`WS6_STATE` in `ws6api.h`** survives a core reload, so its layout must not shift. Add new fields last, just before `spare`, and take the same number of bytes off `spare`.
- **Text records must stay valid.** The game keeps pointers to the position records you give it. Use `WS6_STATE` or memory that is never freed, not a local variable.
- **Other screen shapes.** Test at 16:9, 21:9 and 32:9 (the sizes of `ExtraResolutions` in the ini are always in the Resolution list). Compare widths with `RT_W * g_k`, not with a fixed share of `RT_W`.
- **Kitserver.** The patch does not change Kitserver's own DLLs. Keep it that way.
