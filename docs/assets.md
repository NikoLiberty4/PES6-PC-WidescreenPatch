# Pictures and fonts

The redrawn pictures and the custom font are not in this repository. They are plain files in the folder `widescreen6_assets` of a repository of their own, **PES6-PC-WidescreenPatch-HDAssets**, which lies beside this one:

```
any folder/
  PES6-PC-WidescreenPatch/           the patch: code, build, install (this repository)
  PES6-PC-WidescreenPatch-HDAssets/  the pictures, the fonts and the tools that draw them
```

That repository is not published. Players get the finished folder as a separate ZIP (and the intro video as another), which is not on GitHub; to build and install with the pictures, unpack it and point `WS6_ASSETS` at the folder that contains `widescreen6_assets`.

`WS6_ASSETS=<folder>` names another place for it. The patch builds and works without it.

## How the two fit together

| In this repository | Part |
|---|---|
| `src/ws6/assets.h` | The list: `ASSET(name in the code, "file name")`. It is all the patch knows about the pictures |
| `src/ws6/build.sh` | Compares the list with the folder and names what is missing or never read |
| `as_load()` in `ws6.c` | Reads the files when the core is loaded. Each `name` then points to its file's contents, and `name_end` to their end |

`src/ws6/title_font.h` is the one file here written by a tool of PES6-PC-WidescreenPatch-HDAssets (`hd_title_font.py`): it belongs to `title_font.png`, so both change together.

The log says what was found: `ASSETS: 173 of 173 files, 35759 KB in 73 ms`, with the names of missing files behind it.

**One picture missing:** the game's own is shown in its place.

**Without the folder, or without one of the four `heros` fonts,** the patch still works, with the game's original look and font:

- "High Resolution Menu Assets" shows Off, is greyed out and the cursor skips it. The ini keeps the player's own choice for when the files are back.
- Only the Classic Presentation Style is available. Modern is off, and its row shows Classic, greyed out, in Graphics Settings and in the match's Screen Settings. The ini keeps the choice here too. The same happens whenever High Resolution Menu Assets is off.
- Bold Text has nothing to act on, because it belongs to the custom font.
- The patch's name and version are missing from the start screen, because their letters are a picture.


The intro video `intro_720p.mpg` is not in the list: `video_open()` in `ws6.c` gives it to the game in place of `dat/opmov`, and the game's own is played if it is missing or shows no picture.

## PES 6's own match pictures

`src/ws6/match_orig.bin` (77 KB) holds Konami's original match pictures and scoreboard layouts, and `build.sh` puts it inside the core. When a mod has replaced them, the core puts the originals back in memory, so that Classic and Modern fit; the game's files are not changed. This works without the assets folder too.

It is unchanged Konami data: Git ignores it. Make it from your own, unmodified copy of the PC game, before you build:

```sh
tools/extract_match.py "<game folder>"      # or its dat folder, or an .iso of the disc
```

**A core built with it contains it.** A core built without it works, but keeps a mod's scoreboard, and Classic and Modern are then not available with that mod.

## Add a picture

1. Put the file in `widescreen6_assets` of PES6-PC-WidescreenPatch-HDAssets.
2. Add a line to `assets.h`: `ASSET(my_png, "my_picture.png")`
3. Use it: `gp_decode(my_png, (UINT)(my_png_end - my_png), &w, &h)` returns the pixels, or `NULL` when the picture is not there. Always handle the `NULL`.

How to change one, and which languages have their own: README.md of PES6-PC-WidescreenPatch-HDAssets.
