# To do: PES6 PC

## Session 2026-12-26 (NikoLiberty4's list, all done; tried in a test copy on the Mac)
- [x] Pictures with only a 4x version: only logo_strip went to the screen at 4x everywhere, it has a 2x now. The others are parts of larger sheets or are averaged to their size on screen first.
- [x] Weather sheet corners, both sizes (tools/hd_weather_corners.py).
- [x] Classic, stoppage time: pad icon in place of the board, and one half of the board's digit left behind.
- [x] Classic (and Custom): the game's "Stoppage Time" label again; Modern keeps its running clock on red.
- [x] Penalties in a match: camera of the shoot-out. `[Camera] PenaltyCamera`. Not seen: left end, vertical cameras, Double speed, a real shoot-out after the change.
- [x] Goal kicks: the camera stands still. `[Camera] GoalKickTilt`.
- [x] Goal box background above 1080p (score box seen; the scorer's own box not in full).
- [x] Free kick distance ("48M"): outline like the clock's.

## General
- [ ] **NEXT WEEK (from 2027-01-04, NikoLiberty4 2026-12-29): multicore rendering.** Write the list of optimisation tasks that let the game draw on more than one processor core. Start from what is known: the game does its logic and all its drawing on one thread. Points to look at first:
  - how a frame's time splits between match logic, building the draw calls and Direct3D itself (`[Debug] PerfLog`, on the handheld as well)
  - whether the Direct3D calls can be recorded on the game's thread and carried out on a second one, and which calls need an answer at once (locks, reading back, queries)
  - what the graphics layer (d3d8to9 / DXVK) already does on threads of its own, so that the work is not done twice
  - Kitserver's own hooks on the same calls
- [ ] LATER (NikoLiberty4 2026-12-26): leftover graphics beside the 4:3 area (League Simple Settings tick box; Master League setup, main page, My Team). The fix is written but off: `PARK_OUT` 0 at `park_out()` in src/ws6/ws6.c. Open: a test copy hung twice entering Edit after Training, cause not found; 18 repeat runs did not hang (10 with the fix, 8 without). To pick up: set `PARK_OUT` to 1, build, try Training then Edit in a test copy, look at the four pages, then ask NikoLiberty4 before installing.
- [ ] Pictures with words in French, German, Italian and Polish (NikoLiberty4 2026-12-26: Spanish first, the rest later). The same 12 as in Spanish: position, formation_opd_00, game_01 (clock labels: `hud_labs` in ws6.c), tex_uni_01, lc_icon_m, mo_main00, ml_analysis_field, ml_my11, ml_parameter00, mc_jap, topmenu_logo, tr_msg_font. Needs those languages' PC text files (f_, g_, i_ ...); this copy has only e_text.afs and s_text.afs. Until then the game's own pictures show
- [ ] Things the game parks outside the old 4:3 picture show at the sides (seen in Spanish 2026-12-26; English not checked): tick box right of Formation Settings > Simple Settings in a League; old answers ("P1", "Normal") at the right of the Master League setup; negotiation icons and "A menu ..." at the sides of the Master League main page; a button at the left of My Team
- [ ] **Before release:** test the ready-made PlayStation and Switch Pro layouts (`[Controller] PadLayouts`, on by default) with real pads. The button numbers (`ps_pairs`, `sw_pairs` in `ws6.c`) are not confirmed on hardware. Test on Linux or Windows: Wine on a Mac may number the buttons differently.
  - [ ] DualSense
  - [ ] DualShock 4
  - [ ] Switch Pro
  - For each pad, one at a time:
    1. Set `Log = 1` and `PadRaw = 1` under `[Debug]` in `widescreen6.ini`. Switch Steam Input off for the pad and connect it before starting the game.
    2. On the main menu, press each once, slowly: Cross, Circle, Square, Triangle (Switch: B, A, Y, X); L1, R1, L2, R2; Create / Share / -, then Options / +; L3, R3; D-pad and both sticks up, right, down, left.
    3. Compare the `PADRAW` lines in `widescreen6.log` with the tables and correct them. Then check in the game that every button does what the PS2 one does (Switch by position).
    4. With `ButtonIcons = Auto`, the icons follow the device used last: a key shows key caps, the pad its own icons.
  - Afterwards set `PadRaw` and `Log` back to 0.
  - [ ] Later: a PlayStation or Switch pad plugged in during the game
- [ ] Button Configuration pad picture (2026-12-17: Xbox, PlayStation and Switch Pro are now NikoLiberty4's photos showing triggers and shoulders, white background cut out, tools/padphoto.py, face symbols moved onto their buttons; keyboard picture still open. 2026-12-16: Xbox / PlayStation / Switch example pictures saved as the preset for now, NikoLiberty4 2026-12-17: tools/padart.py -> src/ws6/art/pad_*.svg/png, embedded in the core; to revisit: final art, check in game, part highlights, keyboard picture): replace the whole PS2 gamepad picture with a picture of the real pad for the input device in use (Xbox, PlayStation, Switch Pro; keyboard in use: a keyboard picture with the bound keys marked, from the game's keyboard map F86BF0), following `ButtonIcons` / Auto. The picture is one 256x256-texture sprite (95CEE1, about 336x315 render target pixels) with the four face symbols drawn on top as separate sprites; today only those face symbols follow the device (2026-12-16). The new pictures must keep the buttons where the game expects them (the face symbols and any highlights are placed over the picture), or those overlays need moving too.
- [ ] CPU player names over their heads (postponed by NikoLiberty4 2026-12-17): a further Player Settings > Cursor Display choice that shows names over the CPU players, like the cursor's Player Name. Needs the players' screen positions and names: the cursor sprite holds only a fixed offset (+0C/+10), so find where the game places it. Do not use the PAGE_GUARD trap (crashed the game); [Debug] Watch (debug registers) is safe.
- [x] Side stands while paused at 21:9 (confirmed 2026-12-17) (stad_paused_live, made sturdier 2026-12-17 with a "STADIUM ... pause on/off" log line): check after a fresh game start.

## Frame Limit above 60 FPS (hidden, 2026-12-17)
- The Graphics Settings Frame Limit row is hidden (`GS_FL 0` in src/ws6/ws6.c); `[Widescreen] FrameLimit` in the ini still works.
- Why: the game runs one fixed 1/60 s logic step per drawn frame, so above 60 FPS the gameplay speeds up.
- Game speed byte 3BE095E (0 Normal, 1 Double). Double calls the match simulation 45C9C0 (45CB2F, 45CB46) and the camera update 8693C0 (773145/773153, 99F53F/99F54D) twice per frame.
- Running those on a 60 Hz clock gives normal speed, but motion stays at 60 updates a second. Real smoothness needs interpolation between logic steps. Bring the row back (GS_FL 1) once that works.

## Mouse support: menu input routines (menu map, 2026-12-18)
Found with `[Debug] MenuMap = 1` (logs each new caller of the menu sound 9B8980 with a screenshot). There is no
game-wide list widget: each screen family has its own input routine. Routines that serve several screens are marked *.

| Routine | Screens | Status |
|---|---|---|
| 9E96A0 * | General Settings: Exhibition, League/Cup, International Challenge | done |
| 9D83F0 / 9D84F0 / 9D86A0 | Main menu, sub-list, third list | done |
| A01FE0 / A023F0 | PES-Shop list and sublists | done |
| 9ECED0, 871670, 871D90 | Sound/Graphics Settings, language screens | done |
| 9C5540 (9C6730 rows) | Player Settings (controller sides) | partly |
| 6F3BE0.. * | Small vertical button lists in ML and League (Locker Room, Data, ML Data menus); object [10C8250] | done 2026-12-18 |
| 7CB8D0 * / 7CDB20 / 7CDBC0 | Team management: menu column (7CB8D0) and player list (7CDB20: hover, click, wheel, scroll bar) done 2026-12-18; Set Formation list (7C5970), Edit Position pitch drag (7DD320), L1/R1/Pos Edit prompts done 2026-12-18 (L2/R2 prompts untested) | done |
| 801810 * / 803E70 | Edit menu list (16 call sites) / Edit sub-pages | todo |
| 71E560.. | ML General Settings (same layout as 9E96A0); object [10C89AC], cursor seeker | done 2026-12-18 |
| B09B80, 9E1BE0 / 9E46D0 / 9E54D0 | Team select (exhibition, League/Cup, ML, Int. Challenge flags + LB/RB) | done 2026-12-18 (icon boxes from the draw hook) |
| 720310 / 722250 | ML team select | done (same icon code) |
| 729820 / 729940, 727370, 72F240 | Int. Challenge regions (object [10C8A54]) and Draw (object [10C8A50], direct cursor writes) done 2026-12-18; squad screen 72F240 todo |
| 6EE0B0, 6C8700, 711110 | ML hub icon bar, League hub icon bar, ML Topics (focus from the AFD420 handler hook; the AFD4C0 clear hook crashed every cold start and was removed 2026-12-18) | done 2026-12-18 |
| 9FDB90 / 9FE140 | ML Environment settings (6-answer variant not supported) | done 2026-12-18 |
| 9CD9A0 | Strip Selection | todo |
| 736B30 / 7362F0, 739A60, 746290, 70E9C0, 7445C0, 751A90 / 751D90, 7414F0, 70C5E0, 754B50, 74DBA0 | Data screens (opponent data, dev sheet, calendar, rankings, team info, goal rankings, cup tables, season results) | todo, low priority (scroll lists: wheel may be enough) |
| 9D95F0, 9C24F0, A047D0, B1A810, B1DE00 | PES-Museum list, Option File, Cup Gallery, Save Option File, save-file name | todo |

| AFC700 / AFCA90 * | Shared choice dialogs (Yes / No ...): hook AFCA90 records the dialog, options read from its buffer, cursor byte +9 | done 2026-12-18 (tested on the Int. Challenge squad dialog) |

| 7A0ED0 / 7A1AB0 / 7A1AE0 | In-match pause menu: object [10D313C], cursor +0x18, rows +0x20, skipped rows +0x154; mouse undoes pause_strip's move/scale; sub-pages (centred panels, not full-height sprites) leave it alone | done 2026-12-18 |

Pause sub-pages Screen Settings / Camera Type and the pause Yes/No dialogs (opened by AFC8A0, hooked like AFCA90) have mouse support (2026-12-18).
Not mapped yet: replays, Training, Edit sub-screens.

## Crowd animation is choppy (original game behaviour; parked 2026-12-19)
Goal: smoother crowd animation than the original. Findings so far (debug code in ws6.c, CROWDDIAG / cd_*):
- The stands and crowd are drawn by the static-scenery shader 9264011C (many small DrawIndexedPrimitive batches,
  4..80 vertices, caller 0087B983); hiding it ([Debug] HideVS = 9264011C) removes the whole stadium.
- Ruled out as the animation step: texture swaps between draws, texture re-uploads (LockRect/UnlockRect), vertex data
  rewritten (managed buffers hashed), world matrix, shader constants (only camera/lighting change), DrawPrimitiveUP UVs.
- Not yet checked: index buffer (SetIndices not hooked), stage-1 textures, draws skipped/added per pose (slot
  appearing/disappearing), DEFAULT-pool write-only buffers.
- Next step: [Debug] Burst = 40 (+ ShotFull = 1) in live play with a broadcast camera: save consecutive frames, compare
  crowd crops to measure how many frames each pose lasts and what changes.
- Debug tools available: [Debug] CrowdDiag = 1 (240-frame capture, CD / CDREG / CDVAL / CDUP lines), HideVS = <hex>,
  Burst = N. Remove them when done.

## Stadium selection: "Home Stadium" choice (NikoLiberty4 2026-12-20, parked)
- Wanted: a new value in the pre-match Stadium selection, "Home Stadium", shown with the Random stadium's picture; picks
  the stadium assigned to the home team.
- Open question: where the assignment comes from. PES6's own team data seems to have no home-stadium field. Kitserver's
  Stadium Server (stadium.dll, tested with it) already has this idea: GDB\stadiums\map.txt maps `<team-num>,"<stadium
  folder>"` and a Reset hot-key toggles a "home team" mode (manual section 5.4). In the test copy the GDB stadiums folder is
  empty (only empty_map.txt), so no assignments exist yet.
- Nothing in ws6.c touches the stadium select screen yet: the list, its Random entry and the chosen-stadium variable
  still have to be found.

## Resolution Scale for the 3D only (NikoLiberty4 2026-12-20, parked)
- Now: [Graphics] RenderScale sets the back buffer size (loader.c render_scale), and the game sizes its one render
  target from it, so the 3D, HUD and menus are all drawn at that resolution (50% blurs the text, 200% sharpens it).
- Wanted: the scale for gameplay 3D only; HUD, menus and text always at the native resolution.
- Idea: draw the 3D into our own render target at the scaled size; at the first 2D sprite draw after the 3D (95AA91 /
  95CEE1 / 95E106 callers), scale it into the full-size render target, then let the 2D draw there at full size. The
  same switch point would also suit post effects (FXAA, AA).
- Risks: finding the 3D -> 2D switch on every screen (menu stadiums, edit-mode player model, replays, the pause menu
  over a frozen match, loading screens); the game's own full-screen copies (883021, 88348C final quad) and the CRT /
  colour passes must still see the combined picture.
- First step: log the draw order per screen type (where the last vertex-buffer draw comes before the first sprite).
- 2026-12-25: NikoLiberty4 asked about AMD FSR1 for the 3D and decided to SKIP it, this scale included. FSR1 would need this split first and
  Direct3D 9 shaders (D3D8's ps.1.4 is too small for its upscaling pass). Do not propose again unasked.

- DONE 2026-12-23 (core e4a15481, cam_gauge): Camera Type screen (pause): Zoom and Height rows as sliders like Brightness/Contrast in Graphics Settings instead of a number (NikoLiberty4 2026-12-23).
- Power gauge under CPU players too (CPU kicks; the game draws no CPU gauge: needs the CPU kick power), NikoLiberty4 2026-12-23.
- Stoppage time: keep the clock running (counting past 45:00 / 90:00) instead of the game's "Stoppage Time" text replacing it; the LED board with the added minutes can stay (NikoLiberty4 2026-12-23)

## Result / half-time board: per-half rows on one line with [Font] Enabled (FIXED 2026-12-23)
- Cause: our fc_rowfix, not the game (the earlier note here was wrong: the FRH log skipped y < 150 and so hid the "1st"
  row). The game draws "1st" at RT y ~147 and "2nd" at 185. The totals (cells of ~40 rows, scale only ~1.23x the small text)
  were taken as the row below, so "1st" dropped onto their baseline (goal caption rule), and they were shrunk to 88%.
- Fix: fc_rowfix compares only glyphs of the same cell height (FR_SAME). Checked on the Result screen (core 2d09b048).
- For reference: the game's line advance = font data byte D+3 x the text's y scale + line spacing (95F75A).

## My Best Eleven (Master League): shirts wrong with Kitserver kits (NikoLiberty4 2026-12-26, parked)
- Seen with Arsenal in the Kitserver copy: the collar panel is on the stomach, the sponsor at the hip. The kit picture is intact; the 3D
  shirt model on this page is made for another kit layout (the kit's config.txt says model = 0).
- Likely cause, not proven: Kitserver sets the shirt model only around matches and takes it back elsewhere, also before a Master League
  save (messages "restoring kitinfo edits" in kserv.dll). First step: open the page in the standard copy; its shirts should be right.
- Possible fix, in our DLL only (never Kitserver's): set the game's shirt model while the page is open, put it back on leaving. It must
  never reach a Master League save: test on a copy of the save.

## Does PES6 stay open after its window is closed? (NikoLiberty4 2026-12-26, not reproduced)
- Suspected by NikoLiberty4 with Wine on a Mac. Watched once at 19:06, closed from the paused Training screen: window and process were gone
  within 2 seconds, widescreen6.log ends with "EXIT process ending". The session started at 14:17 has no such line (stuck or force quit: unknown).
- When it happens again: do not force quit; note the screen and how it was closed, then `sample <pid of PES6.exe>` shows where it waits.

## Custom scoreboards of mods (planned for v0.2, NikoLiberty4 2026-12-31)
- Reported for v0.1.1: scoreboards installed in 0_text.afs / e_text.afs do not show. That is `mo_check`: it puts PES 6's own match pictures
  and layouts over a mod's, on purpose, so that Classic and Modern fit.
- With `sb_mod` = 1 the mod's stay and the core leaves the scoreboard alone (`opt.custom`); only the player's choice is missing.
- Tried with a mod's files: under Kitserver pictures and layout load. In the game without Kitserver the match crashed while loading
  (B47279, no memory for a 204 KB picture pack in place of 26 KB): needs a check of the size or more memory first.
