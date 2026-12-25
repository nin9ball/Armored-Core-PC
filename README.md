# Armored Core PC

Native Linux and Windows x86_64 PC port of *Armored Core* (PlayStation, `SCUS-94182` / `SLUS-01323`), running the
decompiled C source on a native SDL3/Vulkan PsyQ runtime. The `psyq/`, `backend/`, and `host/`
layers are structured so *Project Phantasma* and *Master of Arena* can share the same runtime later.

Current version: **`v0.1.2`** (early release — playtesting ongoing).

> This project is developed with AI coding assistance. Features are tracked as work in progress and
> pending human playtesting until verified in-game.

> **Bring your own disc.** This repository contains no ROMs, disc images, retail tables, or
> copyrighted game assets.

## Download & First Run

1. Download `ac1-v0.1.2-linux-x86_64.tar.gz` (Linux) or `ac1-v0.1.2-windows-x86_64.zip` (Windows)
   from the Releases page and extract it to a folder of your choice.
2. Supply your own clean USA PlayStation `.chd`, `.cue`/`.bin`, or `.bin` image (MODE2/2352). Place
   it in the same folder as `ac1` to auto-fill it, or select/drag it into the setup window.
3. Run `ac1` directly (no Python, `chdman`, or Proton required). On Linux and Steam Deck, you can
   also add `ac1` as a Non-Steam Game and launch it natively without setting a compatibility layer.
4. On first run, the built-in setup window opens automatically:
   - Click **Extract** to unpack files into `./assets/ac1/` next to `ac1` and verify against the
     built-in manifests for *Armored Core*, *Project Phantasma*, and *Master of Arena*. Click
     **Launch Game** when finished.
   - Click **Use Directly** (for *Armored Core* USA images) to boot straight from the `.chd`,
     `.cue`, or `.bin` without extracting. The path is saved in `settings.ini` as `disc_image=...`
     (if moved or deleted later, `ac1` reopens the setup window).
   - Switch to **Extract CHD to CUE/BIN** anytime to convert a `.chd` image into `.cue` and `.bin`
     files.

## Features

- **Game coverage:** Full campaign mission overlays, AC Test, split-screen VS Mode, and UDP LAN VS
  multiplayer (replacing the PlayStation Link Cable, configurable directly under Title Screen
  **VS Mode → LAN VS**).
- **Graphics & performance:** Vulkan/SDL3 GPU-accelerated 3D renderer (with CPU software fallback),
  1x–8x internal resolution scaling, output scaling filter (`Nearest`, `Pixel Art`, `Linear`), 4:3,
  16:10, and 16:9 aspect ratios, PGXP geometry/textures/Z-buffer, sharpening, scanlines, and a
  framerate stepper (`Original`, `30`, `60`, `120`, `Unlocked`) keeping combat ticks at native 22 Hz.
- **Controls:** Simultaneous gamepad and keyboard input, proportional twin-stick analog controls,
  separate `ANALOG STRAFE` and `DIGITAL STRAFE` binds, configurable deadzone and response curve,
  New Game presets (`Analog`, `Original`, `Custom`), and `PRESET ANALOG` / `PRESET ORIGINAL` in
  **Control Config**.
- **Native menus & quality of life:** Title Screen `Options` and `Exit Game`, Nest `System` menu
  with `Audio`, `VS`, `Graphics`, `Gameplay`, `TITLE SCREEN`, and `EXIT GAME` entries, native
  `MASTER VOLUME` and `BGM VOLUME` sliders synced with `settings.ini`, per-playthrough Achievements
  viewer tied to `Overall %` (with native-styled unlock toasts), per-save Human+ toggle, autosave
  toggle, startup FMV skip options, and a native-styled `Esc` exit confirmation dialog. Cheats are
  configured in `settings.ini`.
- **Saves & companion media:** Playthrough-paged 99-slot save system with a dedicated auto slot,
  Square delete confirmation, automatic migration of PS1 `.mcd` memory cards placed in `saves/mcd/`,
  custom soundtrack replacement (FLAC/OGG/WAV via `ffmpeg` if installed), custom cutscenes, and
  portable mode (`portable.txt`, `saves/`, `settings.ini`, `music/`, and `cutscenes/` beside `ac1`).

- **Theatre mode:** Keeps a film of each single-player mission and plays it back from the player's
  view, an orbit round any machine, or a free camera, with zoom, photos, and video clips. Off by
  default; see [Theatre mode](#theatre-mode).

## Saves, Settings, and Controls

By default, saves, `settings.ini`, and optional companion media folders (`music/` and `cutscenes/`)
are stored in the per-user SDL preferences directory (`~/.local/share/armored-core-pc/saves/`).

- **Portable mode:** Automatically enabled if `portable.txt`, `settings.ini`, or `saves/` is in
  the same folder as `ac1` (or pass `--portable`). Keep `saves/`, `music/`, `cutscenes/`, and
  `settings.ini` beside the binary.
- **Diagnostic logging:** Off by default. To write `ac1.log` for troubleshooting, set **Gameplay →
  DIAGNOSTIC LOG** (`OFF` / `BASIC` / `FULL`), edit `[Diagnostics]` (`diag_log`, `diag_input`,
  `diag_collision`) in `settings.ini`, or pass `--diag`.
- **PS1 memory card import:** Drop existing `.mcd` memory card images into `saves/mcd/` to import
  saves automatically into the playthrough-paged save system.
- **Custom music & cutscenes:** Put replacement FLAC/OGG/WAV tracks in `music/` and replacement
  videos in `cutscenes/` (requires `ffmpeg` on `PATH`), then enable them under **Audio** or
  **Gameplay**.

### Default keyboard controls

Connected gamepads work simultaneously with the keyboard for Player 1. Pass `--split-pads` to
assign the second controller to Player 2.

| Action | Keyboard default |
| --- | --- |
| D-pad | Arrow keys |
| Cross / Circle | `Z` / `X` |
| Square / Triangle | `A` / `S` |
| L1 / R1 | `Q` / `E` |
| L2 / R2 | `1` or `Tab` / `3` or `Left Shift` |
| Start / Select | `Enter` / `Space` or `Backspace` |
| Exit prompt | `Esc` |
| Soft reset (to Title Screen) | Hold `L1 + L2 + R1 + R2 + Start + Select` |

### Theatre mode

Set `theatre_record=1` under `[Theatre]` in `settings.ini`. Each mission then ends with **WATCH
REPLAY?**; `Esc` → **REPLAYS** lists the last mission and the saved films at any time (not during a
connected LAN match). Films are kept in memory until the next mission unless saved. VS Mode is not
recorded.

| Action | Gamepad | Keyboard |
| --- | --- | --- |
| Play / pause | Cross | `Z` |
| Rewind / forward (paused: one tick) | L2 / R2 | `1` / `3` |
| Speed, 1/8x to 4x | Up / Down | Arrow keys |
| Player view, orbit, free camera | Triangle | `S` |
| Orbit another machine | Left / Right | Arrow keys |
| Turn the camera | Right stick | `I` `J` `K` `L` |
| Orbit distance, free flight | Left stick | `T` `F` `G` `H` |
| Camera height | L1 / R1 | `Q` / `E` |
| Zoom | L1 + R1 + right stick | `Q` + `E` + `I` / `K` |
| Photo | Square | `A` |
| Start / end a video clip | Select | `Space` |
| Hide the HUD, then the bar | Start | `Enter` |
| Show all controls | L3 | `C` |
| Leave | Circle | `X` or `Esc` |

Films, photos, and clips are written to `films/`, `photos/`, and `clips/` beside `settings.ini`. A
saved film can only be opened by the exact build that made it. Clips need `ffmpeg` with libx264 (on
`PATH`, or set `theatre_ffmpeg`).

## Advanced Install

### Prerequisites (building from source)

Linux x86_64 with CMake 3.20+, Ninja, Clang (for `-fms-extensions` / `__ptr32`), `lld`, Python 3
(build-time symbol generation only), and Rust/Cargo (used automatically by CMake to embed the disc
installer library into `ac1`; pass `-DAC_EMBED_INSTALLER=OFF` to skip Cargo). SDL3 is linked
statically into the binary; if no SDL3 package is found, CMake fetches and builds SDL3 3.4.22
automatically (pass `-DAC_FETCH_SDL3=ON` to force building from source, or `-DAC_SDL3_SHARED=ON` to
use a shared system SDL3 package). If SDL3 is installed in a custom prefix, pass
`-DSDL3_DIR=/path/to/lib/cmake/SDL3`.

### Build, test, and run

```bash
# Run embedded installer unit tests
cargo test --locked --manifest-path installer/Cargo.toml

# Build, test, and run (Linux)
cmake -S . -B build/linux64 -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/linux64

# Tests
./build/linux64/gte_test
./build/linux64/disc_fs_test --assets assets/ac1
./build/linux64/pacer_test
./build/linux64/audio_vol_test
./build/linux64/save_test

# Run
./build/linux64/ac1
```

Windows x86_64 builds are supported using **MSYS2 `CLANG64`** (`clang`, `lld`, `llvm`, `cmake`,
`ninja`, `python`) and Rust `x86_64-pc-windows-gnullvm` with
`CARGO_TARGET_X86_64_PC_WINDOWS_GNULLVM_LINKER=clang`:

```bash
cargo test --locked --manifest-path installer/Cargo.toml --target x86_64-pc-windows-gnullvm
cmake -S . -B build/win64 -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ -DAC_FETCH_SDL3=ON
cmake --build build/win64
```

Windows x86_64 builds are tested on Windows Steam Deck; playtesting is ongoing.

### CLI flags

- **Setup & disc:** `--installer`, `--disc IMAGE`, `--install DISC`, `--verify-disc DISC`,
  `--extract-cd CHD`, `--out PATH`, `--assets DIR`
- **Paths & mode:** `--save-dir DIR`, `--portable`, `--no-window`, `--fast`, `--vblanks N`,
  `--log PATH`, `--diag`, `--diag-log`, `--diag-input`, `--diag-collision`
- **Graphics & pacing:** `--renderer <gpu|soft>`, `--scale <1..8>`,
  `--filter <nearest|pixelart|linear>`, `--wide` / `--no-wide`, `--aspect <4:3|16:10|16:9>`,
  `--pgxp` / `--no-pgxp`, `--pgxp-tex` / `--no-pgxp-tex`, `--pgxp-zbuf` / `--no-pgxp-zbuf`,
  `--sharpen <0..100>`, `--scanlines <0..3>`, `--fps <original|30|60|120|unlocked>`
- **Input & camera:** `--camera-dist <100..200>`, `--deadzone <0..50>`, `--split-pads`
- **Audio & FMVs:** `--volume <0..100>`, `--custom-music`, `--music-dir DIR`, `--custom-cutscenes`,
  `--cutscenes-dir DIR`, `--movies`, `--skip-startup-movies`, `--skip-startup-all`, `--skip-movies`
- **Theatre mode:** `--theatre` (record), `--theatre-load FILE` with `--theatre-from VBLANK`; for tests
  `--theatre-at TICK`, `--theatre-press PICTURE:BTN:LEN`, `--theatre-shot PICTURE`, `--theatre-end`,
  `--theatre-check`, `--theatre-hash FILE`
- **LAN VS:** `--lan-host [PORT]`, `--lan-join <HOST[:PORT]>`

## Credits & Contributors

- **[Wyrelade](https://github.com/Wyrelade)** — `DW2-PC` (CC0 1.0) native PsyQ, GTE core,
  SPU/XA/MDEC, and SDL3/Vulkan HD/PGXP rendering backend, plus the original `Armored-Core-Decomp`
  foundation.
- **[nin9ball](https://github.com/nin9ball)** — completed matching C decompilations of
  `Armored-Core-Decomp`, `Armored-Core-PP-Decomp`, and `Armored-Core-MoA-Decomp` (CC0 1.0).
- **SDL3** (zlib license) for windowing, GPU, audio, and controller input.
- **[chd-rs](https://github.com/SnowflakePowered/chd-rs)** (BSD-3-Clause),
  **[eframe / egui](https://github.com/emilk/egui)** (MIT/Apache-2.0), and
  **[rfd](https://github.com/PolyMeilex/rfd)** (MIT) for the embedded Rust disc installer.
- **FFmpeg** (optional runtime tool) for custom music and cutscene decoding.

## License

Project code is released under [CC0 1.0](LICENSE). *Armored Core* and its assets belong to their
respective owners.
