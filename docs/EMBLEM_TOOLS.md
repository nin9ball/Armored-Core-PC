# Emblem editor tools

Painting aids for the garage's emblem editor (FDAT_201), added inside the game's own screen. The game's tools and
timings stay as they are; the emblem menu gains two rows, IMPORT and SAVE. Everything is switched in `settings.ini`.

**Status:** not yet playtested in the full game. See [Checks](#checks).

## Controls

The original editor never reads the stick clicks or the right stick, so the painting tools use those.

| Action | Controller | Keyboard | |
| --- | --- | --- | --- |
| Undo / redo | right stick flicked left / right | `Ctrl+Z` / `Ctrl+Y` (or `Ctrl+Shift+Z`) | repeats while held |
| Mirror | R3 tap | `M` | off, left-right, top-bottom, four ways |
| Pick | L3 tap | `N` | the color under the cursor becomes the paint color |
| Pan | right stick up / down | `I` / `K` | at 4x and 8x zoom |
| Import | IMPORT in the menu | the same, `Ctrl+O`, or drop a picture on the window | |
| Save | SAVE in the menu | the same | |
| More samples | R1 / L1 in SAMPLE | `E` / `Q` | past the game's two pages |
| Delete a saved emblem | Square on it in SAMPLE | `A` | asks first, NO selected |

- The keyboard's right stick (`I` `J` `K` `L`) also flicks: `J` and `L` undo and redo.
- A stick click counts when it is released, and not if the other one was pressed with it.
- While the canvas has the pad, holding `Ctrl` keeps the keyboard's pad keys from the game, so `Ctrl+Z` does not also
  press Cross (`Z`).

## Settings

`settings.ini`, `[Garage]`. There are no rows for these in the options menu.

| Key | Default | |
| --- | --- | --- |
| `emblem_tools` | 1 | all of the below; 0 is the original editor |
| `emblem_undo` | 1 | undo and redo |
| `emblem_mirror` | 1 | mirror drawing |
| `emblem_pick` | 1 | color pick |
| `emblem_pan` | 1 | panning |
| `emblem_grid` | 0 | pixel grid at 4x and 8x |
| `emblem_hint` | 1 | the line under the canvas that names the added buttons |
| `emblem_samples` | 1 | the added sample pages |
| `emblem_import` | 1 | the IMPORT row, `Ctrl+O` and dropped files |
| `emblem_library` | 1 | the SAVE row and the saved emblems' pages (when off, the files stay) |
| `emblem_folder` | empty | where the picture browser opens; written by the browser |

## The tools

- **Undo and redo.** One step per stroke, shape, fill, scroll, CLEAR, sample, color change or import. Picture and
  palette are restored; tool, zoom and view are not. The history is in memory and starts over when the editor opens.
- **Mirror.** Mirrors about the picture's middle whatever the tools plot. A fill runs again from each mirrored seed.
  SCROLL is not mirrored. The canvas shows the axis, and cursors where the copies will go.
- **More samples.** After the game's two pages: saved emblems (when there are any), the ranking's fifteen Ravens and
  From Software, then two mission emblems. They are read from the player's own disc (`MENU_TIM.T`, `RTIM.T`); no game
  picture is in this repository.
- **Import.** IMPORT opens a picture browser limited to the Desktop and Downloads folders and what is inside them. The
  import screen sets framing, fit, scaling, palette, number of colors, dither, background removal and tone, beside the
  64 x 64 result. Square applies (one undo step), Circle cancels. `Ctrl+O` opens the system's file dialog instead.
- **Saved emblems.** SAVE writes `emblems/emblem-YYYYMMDD-HHMMSS.png` in the data folder: a 64 x 64, 16-color indexed
  PNG that loads back exactly. Files can be copied and shared. Deleting sends the file to the Recycle Bin on Windows
  and moves it to `emblems/deleted/` elsewhere.

Picture formats: Windows decodes with WIC (PNG, JPEG, BMP, GIF, TIFF and installed codecs, turned upright by EXIF).
Elsewhere SDL decodes: PNG, BMP and JPEG with SDL 3.4 or later, BMP only with older versions.

## How it is built

- `games/ac1/src/fdat201/fdat201.c` calls the tools at points marked `emblem tools`; each hook does nothing with its
  setting off.
- `host/emblem/emblem_tools.c` is the core: settings, the paint step's hooks, drawing. Each tool has its own file.
- `host/emblem/emblem_host.c` and `emblem_image.c` hold what depends on the system: inputs, files, folders, pictures.
- `psyq/gpu_insert.h` lets the host draw at a given entry of a game's ordering table. The tools draw just after the
  canvas, so the game's cursor and windows cover them, and nothing is written to the game's lists.
- `Psyq_PadFilter` (`psyq/libapi.h`) hands the tools pad 1 each VBlank, and keeps it from the game while the import
  screen is open.

For scripted runs: `AC_EMBLEM_LIBRARY=folder`, `AC_EMBLEM_BROWSE_DIR=folder` and
`AC_EMBLEM_IMPORT_AT=vblank:picture`.

## Checks

`emblem_convert_test`, `emblem_disc_test`, `emblem_history_test`, `emblem_mirror_test` and `emblem_png_test` run without
game data, in CI too.

Still to be checked by a person, in the game:

- the editor's menu with its eight rows, the sample picker's added pages, and deleting a saved emblem;
- stick clicks and flicks on a real controller, and the `Ctrl` shortcuts;
- the file dialog and a dropped picture;
- the tools' drawing under the Vulkan renderer at raised internal resolution;
- Linux: the picture folders, decoding, and `emblems/deleted/`.
