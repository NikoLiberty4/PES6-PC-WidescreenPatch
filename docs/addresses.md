# Memory addresses in PES6.exe

Where the main things on the screen live in the PC version of Pro Evolution Soccer 6, for anyone who wants to build a project of their own.

- **Every address here is used by the patch, or was read in the game's code while making it.** The names are ours: KONAMI's are not public. Bytes nobody has explained yet are left out.
- **Addresses are virtual addresses in hexadecimal**, as a debugger shows them while the game runs. `PES6.exe` always loads at `00400000`, so they do not change from start to start.
- **Pointers do change.** "Pointer at" means: read the address there, each time you need it, and check it before use.
- Offsets (`+18`) and element numbers (`27`) are hexadecimal too. *float*, *dword* (4 bytes), *word* (2) and *byte* give the type.

## Is your PES6.exe the same?

Compare the bytes at these places before you write anything. The patch does the same for each of its roughly 150 places: `patches[]` in `ws6.c` lists them with the bytes expected there.

| Address | Bytes | What it is |
|---|---|---|
| `0095DCE0` | `D9 05 A8 AD B8` | Which 2D pieces are outside the screen |
| `0065C710` | `D9 44 24 04 D8` | Camera zoom |
| `00955B80` | `57 8B 7C 24 08` | Sets a text |
| `0045CE70` | `8B 44 24 04 8D` | Shows or hides the match HUD |

Other mods change code as well. If the first byte is `E9` (a jump), something is already hooked there.

## Program state

| Address | Type | Meaning |
|---|---|---|
| `03BECC60` | dword | What the program is doing: 2 logos, 3 start screen and demo, 4 main menu, 8 match, 14 (decimal) training |
| `03BECC68` | dword | Step within that state |
| `03BE1475` | byte | 1 while the match is paused |
| `00F83FD0` | dword | The game window (`HWND`) |
| `00F83FD8`, `00F83FDC` | dword | Resolution: width, height |
| `00F83FE0`, `00F83FE4` | dword | Size of the picture the game draws into: see [the canvas](README.md#the-canvas) |
| `011631F8`, `011631FC` | dword | Write a new size for that picture here |
| `00F83EAA` | byte | 1 = full screen |
| `00F86BD0` | 1A4 bytes | `settings.dat` in memory. Word `+2` checksum, words `+4` / `+6` resolution, byte `+8` full screen, `+9` brightness, `+A` quality |
| `00414EC0`, `00414EF0` | code | Copy that block out / store it back (memory only, not the file) |
| `00414E80` | code | Returns its checksum |
| `00457570` | code | `(width, height)`: changes the resolution |

## Drawing

### Who draws a piece

Every 2D piece reaches Direct3D 8 through `DrawPrimitiveUP`. The **return address** of that call tells you which kind it is:

| Return address | Draws | Vertex size |
|---|---|---|
| `0095AA91` | Sprites: HUD pictures, icons, texts stored as one picture | 28 bytes |
| `0095CEE1` | Boxes, panels, frames, bars | 28 bytes |
| `0095E106` | Letters, one piece each | 24 bytes |
| `0088348C`, `00883021` | The finished picture on its way to the screen | |

A vertex starts with x, y, z, rhw (floats). In 28-byte vertices the colour is at `+10`, u and v at `+14` and `+18`. 24-byte vertices have no colour of their own: u and v are at `+10` and `+14`, and the colour is the texture factor.

### Which sprite it is

For pieces from `0095AA91`, the game's own objects can be reached from the vertex data (`data`):

| Read | Gives |
|---|---|
| dword at `data - 24` | The layer |
| dword at `data - 24 + 98` | The sprite object |
| sprite `+D8`, dword | Its **picture number**: v x 16 in the high word, u x 16 in the low word, both in texels of its sheet |
| sprite `+9C`, 4 bytes | Colour, R G B A |
| sprite `+118`, byte | 1 = visible |

The picture number is the reliable way to recognise a HUD piece, because it stays the same whatever the resolution and position:

```c
DWORD sprite = *(DWORD *)((BYTE *)data - 0x24 + 0x98);
DWORD picture = *(DWORD *)(sprite + 0xD8);      /* 0x067001B0 = the cursor's triangle */
```

### Squeezing the 2D and widening the 3D

| Address | What the patch does there |
|---|---|
| `0040D04C`, `0040CF1C` | Multiplies the horizontal scale of the 3D projection (`00F84260`, float) by k, so a wide screen shows more of the pitch |
| `0087AED0`, `0087AED6` | The two constants that turn 2D units into pixels sideways, multiplied by k: all 2D becomes narrower round the middle |
| `0095DCE0` | Widens the area outside which 2D pieces are skipped (limits at `03A68098` to `03A680A4`, floats) |

k is 1 at 4:3 and 0.75 at 16:9.

## Match HUD

`03D3759C` is a table of dwords, one sprite object per HUD element. `03D3759C + 27 * 4` therefore holds the sprite of element 27.

### Show and hide

| Address | Type | Meaning |
|---|---|---|
| `0045CE70` | code | `(on)`: the match shows or hides its whole HUD |
| `010104D4` | dword | The request it leaves: bit 1 = on, bit 0 = new request |
| `03D377C4` | dword | Bit 5: a panel is up, such as the scorer's, and hides the HUD |
| `03BE148C` | byte | Bit 0: the teams have changed ends, so left and right are swapped |

### Clock

| Address | Type | Meaning |
|---|---|---|
| `010D2984`, `010D2988` | word | Minutes and seconds shown |
| `00481D50` | code | `(byte *minutes, byte *seconds)`: works them out. Returns the half; the caller adds 45 or 15 |
| `03BE148D` | byte | 0 first half, 1 second half, 2 and 3 extra time, above 3 penalties |
| `03BE098C` | dword | Frames left in the half; 0 in stoppage time |
| `03BE0990` | word | Frames of stoppage time left |
| `03BE147C` | float | How much faster than real time the clock runs |
| `03BE12A4` | byte | Frames per second of the match |
| `01010534` | dword | Minutes on the stoppage board |
| `03BE0EFB` | byte | 1 once they have been announced |
| `007875C0` | code | `(minutes)`: puts up the stoppage board |

| Picture number | Piece |
|---|---|
| `0B10....` (low word below `0C00`) | Digits of clock and score |
| `0B000BA0`, `0B100C20` | Separators of clock and score |
| `08900780`, `08900A20` | "1st", "2nd" |
| `09C00100` | "Stoppage Time" |

### Score

| Address | Type | Meaning |
|---|---|---|
| `010D297C`, `010D2980` | word | Goals shown on the left and on the right |
| `0078E4B0` | code | Copies the real score into those two, every frame |
| pointer at `00B8C6CC` | | Record of team 0; team 1 follows `2F4` bytes later. Word `+8` = goals |
| `03BE14A1`, `03BE14A5` | 4 bytes | Main colour of the home and away team, R G B A, worked out from the kits |
| `010D3C14`, `010D6E3C` | word | Team number, home and away |

### Name plates

| Left | Right | Element |
|---|---|---|
| `27` | `36` | Player's name, one picture |
| `28` | `37` | Position badge |
| `2D` | `3C` | Attack / defence level: box |
| `2E` | `3D` | Attack / defence level: the lit part |

| Address | Type | Meaning |
|---|---|---|
| `010D28C0` | dword | Squad slot of the player on the left plate |
| `010D28C4` | dword | Their team, 0 or 1 |
| `010D28BB` | byte | 1 = stamina bar shown |
| `010D3E23`, `010D704B` | bytes | Shirt numbers of the home and away squad, one byte per slot |
| `0078C9A0` | code | Returns 1 when the plates are on |

For the right plate, add `54` to the three `010D28..` addresses. The frame of a plate has the picture numbers `02C00500`, `024003A0` and `024003C0`.

### Radar

| Picture number | Piece |
|---|---|
| `00100840` | Panel, lying at the bottom |
| `03100A00` | Panel, upright at the side (Vertical cameras) |
| `06500120` | Players |
| `06500010` | Ball |
| `06E00120` | Ring round your player |

`00782A50` returns the Radar setting (0 to 2) and `00782A90` sets it.

### Player cursor

| Address | Type | Meaning |
|---|---|---|
| `03D37420` | 8 x `2C` bytes | One entry per controller. Dword `+4` cursor number, `FF` = unused; `+8` team; `+20` text: 0 and 1 a number, 2 the player's name |
| `03D37714` | 4 dwords | Sprite objects of the triangles |
| `03BECC84` | word | Width of the picture for the cursor (512): beyond its edges, the triangle becomes an arrow |

| Picture number | Piece |
|---|---|
| `067001B0` | Triangle |
| `078009C0` | Number |
| `06700290`, `06700370`, `06700450` | Arrow at the edge: up, right, left |

### Replays and highlights

| Piece | How to recognise it |
|---|---|
| "Replay" | Letters (`0095E106`) alone at the top left, with no box behind them |
| Sponsor box (Canon) | A sprite with a 128x128 texture of its own: u 0 to 1, v 0 to 0.4, top right |
| "Highlights" | Picture number `07D007D0` |

## Pause menu

| Address | Meaning |
|---|---|
| pointer at `010D313C` | The pause menu. Dword `+18` cursor row, `+20` number of rows, byte `+154 + row` = 1 for a greyed row |
| pointer at `00BEE2C8` | The open page: Camera Type or Screen Settings. Dword `+18` cursor row, `+20` number of rows |
| `007B6100` | Builds Screen Settings |
| `007B58C0` | Draws its values again after a change |
| `00BF1FE8` | Its rows' Left / Right functions, in pairs |
| `00AFD420` | Registers a function for a button |

The game draws the menu at the top left of the 4:3 picture. In units of 512 x 448, the rows are 20 high and the first one is centred at y 80. There are no fixed coordinates to write: the patch moves the pieces while they are drawn (`pause_strip()`, `pm_shift()`).

## Menus

### Main menu and lists

| Address | Type | Meaning |
|---|---|---|
| `03A70CA8` | dword | Main menu cursor: 0 Match to 10 (decimal) Exit |
| `03A79B44` | dword | Cursor in the list below it, such as Options |
| `03A79B48` | dword | Cursor one level further down, such as Language |
| `03A79AD6` | word | Level that is open: 1 the list, 2 the one below it |
| `03A79AE0` | dword | Set it to have the menu drawn again |
| pointer at `03A79AE4` | | The elements of the page |
| `009D83F0`, `009D84F0`, `009D86A0` | code | Input of those three levels |
| `009B8980` | code | `(sound)`: menu sounds. `8400F802` cursor, `8400F803` value changed |

### Menu headers

A header has no address of its own. It is a bar from `0095CEE1`, followed by the letters of the title from `0095E106`. In 1024ths of the picture's height, the bar goes from y 0 to 80, over the whole width of the 4:3 picture, and the letters stand between 25 and 71. The patch recognises them that way and moves the letters: search for `MenuTitleInCorner`.

### Help text and button prompts

| Piece | How to recognise it, in 1024ths of the height |
|---|---|
| Help bar | Bar from `0095CEE1`, y 875 to 935, the whole 4:3 width |
| Strip below it | The next bar, down to the bottom |
| Button prompts | Letters and icons from `0095E106`, from y 938 on. Each has a rounded box of nine sprites, y 942 to 999 |

| Address | Type | Meaning |
|---|---|---|
| `009C2740` | code | `(text number)`: shows a help text |
| `00AFDA90` | code | `(string)`: shows any text in the help bar |
| `00F86BF0` | bytes | Keyboard key of each game button, as DirectInput codes; `FF` = none |
| `00F86BDC` | entries of `2C` bytes | Controllers. Entry n is at `00F86BDC + n * 2C`, n from 1 to 8 |

The buttons in prompts are characters of the game's font, for example `8287` up, `8288` right, `8285` down and `8286` left.

## Texts

| Address | Call | Does |
|---|---|---|
| `00955B80` | `(text, string)` | Changes a text object's string, in UTF-8 |
| `00955DC0` | `(text, &rgba)` | Changes its colour |
| `009557E0` | `(parent, definition, number)` | Makes a new text object |
| `00B0B4C0` | `(number, ...)` | Gives the string of a text number in the game's language |

A text object's place is its *record*, see [positions.md](positions.md#coordinates).

## Camera

| Address | Type | Meaning |
|---|---|---|
| `03BE0913` | byte | Camera type of the match |
| `03BE0912` | byte | Kind of scene |
| `0065C710` | code | `(float)`: sets the zoom |
| `0065D250`, `0065D290` | code | Set the camera's place, and the point it looks at |

## Advice for your own project

- **Recognise, then change.** Most of the HUD has no "x" and "y" to overwrite: the game works positions out again for every frame. Change the piece as it is drawn.
- **A frame can be drawn more than once.** When the game is late it makes up to three pictures for one that is shown. Count pictures, not calls to `Present`.
- **The HUD's layers are made new for each match.** Learn them from a piece you know, such as a digit of the clock, instead of keeping their address.
- **Test in Training too.** It draws HUD pieces with the menus' routines.
- **To find something that is not listed,** use the patch's log: [Find out what draws an element](positions.md#find-out-what-draws-an-element).

Corrections and additions are welcome.
