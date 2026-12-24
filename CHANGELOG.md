# Changelog

All notable user-facing changes to *Armored Core PC* are documented here.

## [Unreleased]

### Changes
- **Garage emblem editor tools (pending human playtesting):** Added undo/redo, mirror drawing, color pick, canvas panning, an optional pixel grid, extra sample pages (the Ravens and mission emblems), importing a picture as an emblem (`IMPORT`, `Ctrl+O`, or drag-and-drop), and saved emblems (`SAVE`, kept as PNG files in `emblems/`). Each can be turned off under `[Garage]` in `settings.ini`; `emblem_tools=0` restores the original editor. See `docs/EMBLEM_TOOLS.md`.

## [0.1.2] - 2026-12-24

Early release; playtesting ongoing.

### Changes
- **Windows x86_64 gameplay and physics fixes:** Fixed MS x64 ABI mismatches on actor state callbacks (`unk50`) and cross-TU narrow prototypes that caused MTs and the player to fall through floors and blocked movement/action inputs in missions (verified on Windows Steam Deck in Raven Test).
- **SDL3 3.4.22 & Steam Input fixes:** Upgraded SDL3 to `3.4.22` and fixed Steam Input device lifecycle and overlay event handling.
- **Opt-in diagnostic logging:** Diagnostic log output (`ac1.log`) and verbose input/collision traces now default to off. Enable them via **Gameplay → DIAGNOSTIC LOG** (`OFF` / `BASIC` / `FULL`), `[Diagnostics]` (`diag_log`, `diag_input`, `diag_collision`) in `settings.ini`, or `--diag` / `--diag-log` / `--diag-input` / `--diag-collision` / `--log PATH` (toggle UI pending human testing).

## [0.1.1] - 2026-12-24

Early release; playtesting ongoing.

### Changes
- **Windows x86_64 native build:** Added a standalone Windows x86_64 (`ac1.exe`) build with static SDL3 and static C++ runtime (no external DLLs required; pending human testing on Windows hardware).
- **Soft-reset shortcut:** Added PlayStation-style soft-reset chord (`L1 + L2 + R1 + R2 + Start + Select`) to reboot cleanly back to the Title Screen from gameplay or menus while skipping startup splashes/FMVs once (pending human controller testing).

## [0.1.0] - 2026-12-24

First public Linux x86_64 release (early release; playtesting ongoing).

### Highlights
- **Single-binary native port with built-in first-run setup:** Launch `ac1` directly with no Python or `chdman` required. The embedded Rust setup window auto-populates a disc image in the same folder as `ac1` (or accepts drag-and-drop / browsing) and supports:
  - extracting and SHA-1 verifying USA `.chd`, `.cue`/`.bin`, or `.bin` images into `./assets/ac1/`,
  - reading a verified *Armored Core* (USA) image directly (**Use Directly**, saved as `disc_image` in `settings.ini`),
  - converting `.chd` images to `.cue`/`.bin` (`Extract CHD to CUE/BIN` / `--extract-cd`).
- **Graphics & pacing:** SDL3/Vulkan GPU-accelerated 3D renderer with CPU software fallback, 1x–8x internal resolution scaling, output scaling filters (`Nearest`, `Pixel Art`, `Linear`), 4:3 / 16:10 / 16:9 widescreen, PGXP geometry/textures/Z-buffer, sharpening, scanlines, and an `Original` / `30` / `60` / `120` / `Unlocked` framerate stepper keeping combat ticks at native 22 Hz.
- **Audio & media:** Sample-clocked retail SEQ sequencer, working native `MASTER VOLUME` and `BGM VOLUME` sliders, optional custom music replacement (FLAC/OGG/WAV via `ffmpeg`) with shuffle/loop controls, optional custom cutscenes, and startup FMV skip options.
- **Controls:** Simultaneous gamepad and keyboard input, proportional twin-stick analog controls, separate `ANALOG STRAFE` and `DIGITAL STRAFE` binds, deadzone and curve settings, New Game presets (`Analog`, `Original`, `Custom`), and `PRESET ANALOG` / `PRESET ORIGINAL` directly inside **Control Config**.
- **Native menus & achievements:** Merged `Audio`, `VS`, `Graphics`, and `Gameplay` options pages, Nest `System` menu with `TITLE SCREEN` and `EXIT GAME`, native-styled `Esc` exit confirmation, per-playthrough Achievements viewer tied to `Overall %` with native-styled unlock toasts, and a per-save Human+ enhancement toggle.
- **Saves & portable mode:** Playthrough-paged 99-slot save system with a dedicated auto slot, Square delete confirmation, optional Nest autosave, automatic `.mcd` memory card import from `saves/mcd/`, and automatic portable mode when `portable.txt`, `settings.ini`, or `saves/` sits beside `ac1` (including hardlinked binaries).
- **Multiplayer:** Split-screen VS Mode and UDP LAN VS multiplayer (configurable under **VS Mode → LAN VS**).
