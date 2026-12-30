# Moving things on screen

## Coordinates

The game draws its 2D into a picture `RT_W` wide (Resolution x Resolution Scale, see [the canvas](README.md#the-canvas)) and `*(int *)0x00F83FE4` high. That picture is then stretched over the screen, so positions do not depend on the resolution. `x` grows to the right, `y` grows **down**.

Menus and HUD were designed on a 512 x 448 page. Convert page units like this:

```c
float ux = RT_W * g_k / 512.0f;                    /* one unit across */
float uy = *(int *)0x00F83FE4 / 448.0f;            /* one unit down */
float c  = RT_W * 0.5f;                            /* centre of the screen */
```

`g_k` keeps the old 4:3 shapes from being stretched: 1 at 4:3, 0.75 at 16:9, less on wider screens. The original 4:3 picture runs from `c - c * g_k` to `c + c * g_k`.

Text objects are placed through **records**, arrays of `short` in 1/16 of a page unit: `[2]` x, `[3]` y, `[5]` width, `[6]` height. To move a text 4 units down, add 64 to `[3]`. A `y` of 30000 is far below the screen and is how texts are hidden.

## Where each element is placed

| Element | Change this |
|---|---|
| Side margin of clock, score, stoppage board, pause menu, menu titles, main menu logo | `hud_edge()`: `32.0f` of 512 |
| Height of clock and score, and the point they scale from | `hud_ty()` |
| Bottom line of name bars and radar when scaled | `hud_by()` |
| Clock and score only, sideways | `hb_dx()`, applied by `hb_shift()` |
| Name bars, sideways, when they sit in the corners | `bar_in_dx()`: has its **own** `32.0f` |
| Pause menu | `pm_dx()`, `pm_shift()` |
| Panels on the right of the pause menu | `pr_shift()` |
| Pages opened from the pause menu (scaled with UI Scale) | `subpage_scale()` |
| Match Screen Settings, height of the page | `SS_LIFT` |
| Graphics Settings, height of the page | `GS_UP` |
| Graphics Settings, places of rows and texts | `gs_place()` |
| Main menu logo and list | `mm_dx()`; `mm_uv()` places the background picture |
| Lists under the main menu (Options, Language) | `list_dx()`, `list_box()` |
| Start screen | `title_uv()` |
| Help strip at the bottom of menus | `menu_foot()`, `help_dx()` |

**Tested example.** In `hud_edge()`, `(32.0f / 512.0f)` was changed to `(64.0f / 512.0f)`. Clock, score and pause menu moved further in, and the name bars stayed where they were.

## Move one element only

If a function above covers several things, add your offset to the narrowest one. To move only the score 6 units left, change `hb_shift()`, where `side` above 0 is the score:

```c
float dx = hb_dx(side);
if (side > 0) dx -= 6.0f * RT_W * g_k / 512.0f;    /* new line */
```

This example was not run.

Do not add offsets inside `hb_dx()`. It remembers the previous frame's value, so an offset there can add up.

## Find out what draws an element

`dpup_inner` sees every 2D piece. `RET` is the address in the game that asked for the drawing:

| `RET` | Draws |
|---|---|
| `0x0095AA91` | Sprites: icons, HUD pictures |
| `0x0095E106` | Letters |
| `0x0095CEE1` | Boxes, panels, frames, row tints |
| `0x0088348C` | The finished picture going to the screen: leave it alone |

To find an unknown piece:

1. With the element on screen, change `[Debug] Shot` in the ini to another number and save. The patch puts a screenshot in the `shots` folder and logs what it saw:
   - `SSCAP` lines: every 2D piece of one frame, with `ret`, texture size and corners. Most HUD pieces are logged *before* the patch moves them.
   - after `PGDUMP`: the texts of the current menu page and their boxes.
2. Divide the logged `x` and `y` by `ux` and `uy` to get page units, and match them against the screenshot.
3. Recognise the piece by `RET`, size and place, and move its corners:

```c
for (i = 0; i < 4; i++) {
    float *v = (float *)((BYTE *)data + i * stride);
    v[0] += dx;                                    /* x */
    v[1] += dy;                                    /* y */
}
```

Put your rule before `subpage_scale` and the other scaling steps. They change the numbers you are comparing with.

## Traps

- **Boxes, letters and icons are separate pieces.** Move all three, or the text leaves its box.
- **The mouse has its own positions.** If you move a menu, change its rectangles in `ms_page()` too.
- **Recognise pieces by size relative to `RT_W * g_k`.** A check such as "wider than half of `RT_W`" is right at 16:9 and wrong at 21:9.
- **UI Scale.** Test at 100 and at 50. Scaling moves pieces towards an anchor, so an offset added before it shrinks as well.
- **Modern scoreboard.** It is drawn by the patch itself, in the functions beginning with `mb_`. Changes for Classic do not always apply.
