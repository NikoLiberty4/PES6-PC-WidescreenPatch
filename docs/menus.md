# Adding menu entries and rows

Pick the place first. It decides how much work it is.

| What you want | Where it appears | Work | Example |
|---|---|---|---|
| **Picture setting** | Page 2 of Graphics Settings *and* of the match's Screen Settings | Easiest | [diff](examples/picture-setting.diff) |
| **Graphics Settings row** | Main menu > Options > Graphics Settings, page 1 | Medium | [diff](examples/graphics-settings-row.diff) |
| **Screen Settings row** | Pause menu > Screen Settings, page 1 | Medium (one spare row), then hard | [diff](examples/screen-settings-row.diff) |
| **Options entry** | Main menu > Options | Medium | [diff](examples/options-entry.diff) |

**What was tested.** All four examples ran together in one build at 1920x800: shown, changed with the controller, saved. That was before their texts moved to `translations.h`. In the new form, the Frame Rate Counter and Competition Logo rows were seen in Spanish in a match; the other two only compile. The mouse was not tested. The examples are not part of the patch; read them next to the steps below and type the changes in. Lines beginning with `-` are removed, `+` are added.

**The examples are patterns to read, not patches to apply.** `ws6.c` has changed since they were written: only the Options entry still applies (`git apply --ignore-whitespace`). For the others, follow the steps below and compare with the diff.

Two examples use the same table of help texts, `gs_help[]`, so expect to merge them by hand if you want both.

## Translations

Every text the patch adds is in [translations.h](../src/ws6/translations.h), in the game's six languages. A row needs up to three: its name, its help line and the words for its values.

```c
TXT(FPS_COUNTER, EN("Frame Rate Counter"), FR("..."), DE("..."), IT("..."), ES("..."), PL("..."))
```

- **In the code** write `T_FPS_COUNTER` in tables such as `pic_label[]` and `gs_help[]`, and `tx(T_FPS_COUNTER)` where the text itself is needed. `tx()` returns the language the game is set to.
- **A language you leave out** shows the English text.
- **On / Off** exist already: `T_ON`, `T_OFF`.
- **Length:** a label takes about 30 letters, a value about 16. Help lines scroll when they are too long.
- **The ini keeps English words** in every language. Never write a `tx()` text to it.
- **To check a language**, set `[Debug] Language = FR`.

---

## 1. Picture setting

A setting that takes effect and is saved at once. One change puts it on both pages. The example adds **Frame Rate Counter**, On / Off.

Each setting has a number in `enum { PIC_STYLE, PIC_BRIGHT, ... PIC_N }`. The arrays below it follow the same order.

| Step | Where | What to add |
|---|---|---|
| 1 | `enum PIC_*` | `PIC_FPS`, just before `PIC_N` |
| 2 | `pic_label[]` | The row's name: `T_FPS_COUNTER`, added to `translations.h` |
| 3 | `pic_max[]` | Highest value. Values start at 0, so On / Off is `1` |
| 4 | `pic_wrap[]` | `1` = goes round from last to first |
| 5 | `pic_slot[]` | A free slot number (below) |
| 6 | `pic_slider()` | `&& i != PIC_FPS`, or the row shows a gauge instead of text |
| 7 | `pic_get()` | Return the current value |
| 8 | `pic_set()` | `case PIC_FPS:` set the option and call `ini_put` |
| 9 | `pic_text()` | The words for each value |
| 10 | `gs_rows[1]` (second list) | The slot number, where the row should appear |
| 11 | `gs_help[]` | The help line (`T_...`), at the slot's position |
| 12 | `gs_defaults()` | The default value, for the **Default** prompt (Square) in Graphics Settings: `gs_def_row(slot, value)` |

**Slots.** Graphics Settings has `GS_SLOTS` (20) slots, 0 to 19. **None is free** (15 is Skip Intro and 16 is Skip Gameplay Demo since 2026-12-26, 18 is Presentation Style since 2026-12-27). For a new one, raise `GS_SLOTS` and add to the end of `gs_help[]`. A slot is only an identity; the order on screen comes from `gs_rows`.

---

## 2. Graphics Settings row (page 1)

Values here are applied when the player chooses OK. Back asks first whether to discard them. The example adds **Intro Video** in slot 15. It was written before the real **Skip Intro** (15) and **Skip Gameplay Demo** (16) rows existed, so use it as a pattern, with a new slot 20 (raise `GS_SLOTS` to 21; 0 to 19 are taken); search `ss_sk_` in `ws6.c` to see the real rows.

| Step | Where | What to add |
|---|---|---|
| 1 | `gs_rows[0]` (first list) | `15`, where the row should appear |
| 2 | `GS_N` | One more row: `10 +` becomes `11 +`. The panel grows by itself |
| 3 | Beside `ss_af_row` | A 16-byte record: `ss_iv_row[16]` |
| 4 | `gs_slot()` | `L == 15 ? ss_iv_row :` |
| 5 | Above `pic_show()` | The value's text object, the value shown, and a function that writes the text |
| 6 | `ss_mm_setup()` | Take the current value; `own_row(record, value, max, wrap)` |
| 7 | `ss_mm_apply()` | See whether the player changed the record; update the text |
| 8 | `ss_page()` | Create label (`tx(T_...)`) and value next to the lines for Anisotropic Filtering |
| 9 | `ss_page()`, **two** places | Reset the text object to 0 where `ss_af_text` is reset. If you miss one, the game may write to a text that is gone |
| 10 | `ss_mm_commit()` | Store the new value and save it |
| 11 | `gs_help[]` | The help line for slot 15 (`T_...`) |
| 12 | `gs_defaults()` | The default value, for the **Default** prompt (Square): `gs_def_row(slot, value)` |
| 13 | `ss_values()` | The value shown, so that Back knows it was changed and asks |

Slots 15 and 16 have their places in `gs_place()` through `gs_heap[PIC_N + 1]` and `gs_heap[PIC_N + 3]`. For slot 20, make `gs_heap` one entry longer where it is allocated and add a matching `rec[20][0]` and `rec[20][1]` line in `gs_place()`.

---

## 3. Screen Settings row (match)

First ask whether a picture setting (section 1) would do. It appears in the same screen with far less work.

The game has rows 0 to 8 and the patch adds:

| Row | Setting | Text pair | Left / right handler |
|---|---|---|---|
| 9 | Ball Marker | `ss_txt` | `ss_ball_lr` |
| 10 | Gameplay UI Scale | `ss_txt2` | `ss_rs_left`, `ss_rs_right` |
| 11 | CPU Player Name | `ss_txt3` | `ss_cpu_lr` |
| 12 | Competition Logo (**switched off**) | `ss_txt4` | `ss_logo_lr` |

Presentation Style is not here: since 2026-12-27 it is the first picture setting (`PIC_STYLE`, page 2). The example file was written before that, so its row numbers are one higher than the ones below.

### Use the spare row

Row 12 is complete but hidden, so it is the simplest start. The example only switches it on:

1. `SS_EXTRA` from 3 to 4
2. `ss_order()`: `SS_EXTRA == 4`
3. `ss2_build()`: `SS_EXTRA != 4`
4. `SS_ROWS` from 12 to 13
5. `ss_rows[]`: add `12` where the row should appear, top to bottom

To turn it into your own setting, also change three things:

- **Label:** `T_COMPETITION_LOGO` in `ss_screen_built()`
- **Value text:** the `ss_txt4` line in `ss_value_update()`
- **Action:** `ss_logo_lr()`, which runs for both left and right

### Add another row after that

Not tested, but this is every place row 12 uses. Copy each for row 13:

1. `WS6_STATE`: nothing to add, `ss_txt5`, `ss_rec_label5` and `ss_rec_value5` are there and free. For a row after that, add a `WS6_CAMTXT` and two `short[12]` records, following the rule for `WS6_STATE` in the [guide](README.md#traps)
2. `ss_screen_built()`: the `memset`, and a copy of the `SS_EXTRA >= 4` block with `5 * SS_ROW_Y`
3. `ss_screen_new()`: reset the text objects to 0
4. The list of records `r1[]` in `ss2_flip()`, which hides page 1's texts while page 2 is open: the free pair is in it already; for another one add yours **and raise the loop's `10` to `12`**
5. `ss_value_update()`: the value text
6. A handler, and both chains `cur == nr ? ... : cur == nr + 1 ? ...` in `ss_vis()`. `nr` is 9, so row 13 is `nr + 4`. The last handler has no test of its own, so give row 12 one: `cur == nr + 3 ? ss_logo_lr :`
7. The numbers from "Use the spare row", each one higher
8. Striping: odd rows are tinted. The `ext >= 3` and `ext >= 5` blocks in `dpup_inner` draw rows 11 and 13; row 15 would need another

---

## 4. Options entry

The example adds **Picture Settings** as slot 10. It opens page 2 of Graphics Settings.

| Step | Where | What to change |
|---|---|---|
| 1 | `translations.h` | Name and help text, beside `GRAPHICS_SETTINGS` |
| 2 | `opt_list()` | `mine[7] = 0x00060001;`, `count = 8`, and a loop that names both rows, 6 and 7 |
| 3 | `patches[]`, `"options count"` | New byte `0x0A` to `0x0B` |
| 4 | `help_pick()` | Return the new help text when the cursor is on slot 10 |
| 5 | `slot_stub()` | `jne 1f` to `jb 1f`: slot 9 **and above** open our page |
| 6 | `ss_page()` | Choose the page from the slot: `gs_pg = *(int *)0x03A79B44 == 10;` |
| 7 | `ms_page()` | Mouse: row count 7 to 8, and `10` added to `opt_ent[]` |

`0x03A79B44` is the slot under the cursor and `0x03A70CA8` is the open menu (6 = Options). Slots 1, 6 and 7 are hidden, which is why the seventh row is slot 9.

In the example the page's title still reads "Graphics Settings". A page with contents of its own is a bigger job, because Graphics Settings is really the game's Sound Settings screen in disguise. Adding rows to it is the practical way.

---

## Checklist

- Up and down reach the row and leave it in both directions.
- Left and right change the value; the text follows.
- The value is still there after closing the page, and after restarting the game.
- The help line is right.
- The texts fit in the other languages (`[Debug] Language`).
- The frame ends exactly under the last row, at 16:9 and at 21:9.
- The mouse still selects the right rows, if you use it.
