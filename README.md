# VV Edit — Modern Video Editor

[![Build](https://github.com/salom600/vv/actions/workflows/build.yml/badge.svg)](https://github.com/salom600/vv/actions/workflows/build.yml)
[![Auto-Repair](https://github.com/salom600/vv/actions/workflows/auto-repair.yml/badge.svg)](https://github.com/salom600/vv/actions/workflows/auto-repair.yml)

A fast, modern, multi-track **video editing program written entirely in C++17**, for **Windows** and **Linux**.
Built with **SDL2** (windowing/audio), **Dear ImGui** (GPU-accelerated UI) and **FFmpeg** (decode of video/audio/images).

![layout](https://img.shields.io/badge/layout-media%20%E2%86%92%20preview%20%E2%86%92%20timeline-blue)
![tools](https://img.shields.io/badge/tools-Select%20%7C%20Razor%20%7C%20Trim%20%7C%20Text-yellow)
![transitions](https://img.shields.io/badge/transitions-Cross%20Dissolve-green)

```
+--------------------------------------------------------------+
| File  Edit  Help                    VV Edit                   |
+----------+----------------------------------------+----------+
| MEDIA    |  [Select][Razor][Trim][Text]           | PROPERT. |
| POOL     |                                        | clip:    |
|          |        PREVIEW (with text overlays     | position|
| import   |         and cross-dissolve transitions) | duration|
| list ... |  |<  <<  Play  >>  >|   00:00:00       | volume  |
+----------+----------------------------------------+ opacity |
| TRACKS   | RULER  00:01  00:02  00:03  00:04 ...  | fade:   |
| V1 L V M | [====clip====]  [==T:text==]            | in/out  |
| A1 L M   | [~~~~wave~~~~]            [~wave~]     |         |
+----------+----------------------------------------+----------+
```

## Features

### Core Editing
- **Media import** — video (mp4/mov/mkv/webm/...), audio (mp3/wav/ogg/flac/...), images (png/jpg/webp/...) — via the built-in file browser **or drag & drop** onto the window.
- **Multi-track timeline** — unlimited video and audio tracks, add/remove freely.
- **Track controls** — per-track **lock** (protect from edits), **video output toggle** (eye), **mute**.
- **Preview player** — realtime video preview with transport (go to start/end, ±1s, play/pause), timecode display.
- **Audio playback** — real-time mixing of all audible clips with per-clip volume and master volume.
- **Projects** — save/load `.vvproj` (JSON) projects; missing media is flagged safely, never crashes.
- **Undo/Redo** — Ctrl+Z / Ctrl+Y across all timeline edits.
- **Robust by design** — every FFmpeg/SDL call is checked, errors surface in the UI, the frame loop recovers from exceptions.

### Editing Tools (NEW in v1.1)
- **Select/Move Tool** (V) — Default tool for selecting, moving, and trimming clips. Click and drag clips to move them between tracks; drag clip edges to trim.
- **Razor/Cut Tool** (B) — Click on any clip to split it at the exact click position. The clip is divided into two independent clips. Press **S** to split the selected clip at the playhead.
- **Trim Tool** (T) — Dedicated edge-trimming mode. Click near a clip's left or right edge to trim without accidentally moving the clip. Center clicks do nothing (preventing unwanted moves).
- **Text/Type Tool** (Y) — Click on any video track to create a text clip. Text clips support:
  - Multi-line text editing
  - Adjustable font size (12–200px)
  - Text color with alpha
  - Background color with alpha (for subtitle-style boxes)
  - 5 position presets: Center, Top, Bottom, Top Left, Bottom Left
  - Perfect for titles, speaker names, subtitles, translations, and annotations

### Transitions (NEW in v1.1)
- **Cross Dissolve** — Each clip has adjustable **Fade In** and **Fade Out** durations (0–5 seconds). When clips are adjacent or overlapping, the fade-out of one clip blends with the fade-in of the next, creating a smooth cross-dissolve transition.
- **Quick Preset** — The "Cross Dissolve (0.5s)" button in the Properties panel sets both fade-in and fade-out to 0.5 seconds for instant transitions.
- **Visual Indicators** — Blue tinted regions at clip edges show where transitions are active on the timeline.
- **Multi-layer Compositing** — The preview renders all visible clips at the playhead with their transition opacity, enabling true cross-dissolve previews.

### Keyboard Shortcuts
| Key | Action |
|-----|--------|
| V | Select/Move tool |
| B | Razor/Cut tool |
| T | Trim tool |
| Y | Text/Type tool |
| S | Split selected clip at playhead |
| Space | Play/Pause |
| Del | Delete selected clip |
| Ctrl+Z | Undo |
| Ctrl+Y / Ctrl+R | Redo |
| Ctrl+D | Duplicate clip |
| Ctrl+S | Save project |
| Ctrl+O | Open project |
| Ctrl+I | Import media |
| Home / End | Jump to start / end |
| ← / → | Step one frame (Shift = 1 second) |

## Download

Every push to `main` is built by GitHub Actions and published automatically:

- **Releases → [Continuous Build](https://github.com/salom600/vv/releases/tag/continuous)**
  - `vv-editor-windows-x64.zip` — unzip anywhere and run **`vv-edit.exe`** (all DLLs included, no installation).
  - `vv-editor-linux-x64.tar.gz` — extract and run `./vv-edit` (needs system SDL2 + FFmpeg runtime packages).
- Build history: [Actions](https://github.com/salom600/vv/actions)

## Build from source

Requirements: **CMake ≥ 3.16**, a C++17 compiler (MSVC 2022 / GCC 13+), **SDL2** and **FFmpeg** development packages (libavformat, libavcodec, libswscale, libswresample, libavutil).

```bash
# Linux
sudo apt install build-essential cmake libsdl2-dev \
  libavformat-dev libavcodec-dev libavutil-dev libswscale-dev libswresample-dev libgl1-mesa-dev
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j

# Windows (MSVC) - with downloaded dev packages
cmake -B build -G "Visual Studio 17 2022" -A x64 ^
  -DSDL2_DIR=C:/deps/SDL2-2.30.10/cmake -DFFMPEG_ROOT=C:/deps/ffmpeg
cmake --build build --config Release
```

Dear ImGui is vendored in `external/imgui` — no submodules needed.

## CI/CD Pipeline

The project includes a robust CI/CD pipeline with automatic repair:

- **Build Workflow** (`.github/workflows/build.yml`) — Builds Windows and Linux binaries on every push/PR, uploads artifacts (90-day retention), and publishes a continuous release.
- **Auto-Repair Workflow** (`.github/workflows/auto-repair.yml`) — Monitors build results every 30 minutes. On failure, it:
  1. Downloads and analyzes build logs
  2. Identifies common failure patterns (missing deps, CMake errors, compilation errors, download failures)
  3. Creates a GitHub issue with detailed error analysis
  4. Automatically re-runs failed jobs
  5. Closes issues when builds succeed

## Project layout

```
src/
  main.cpp         window/context/main loop (SDL2 + OpenGL), loads UI + text fonts
  App.h/.cpp       editor state, layout, menus, transport, undo, tool management
  Media.h/.cpp     FFmpeg probing, video decode, audio preload, GL textures
  Project.h/.cpp   tracks/clips model + JSON project save/load (with text/transition fields)
  AudioEngine.*    SDL audio device + realtime timeline mixer
  Timeline.cpp     ruler, track headers, clip drag/trim/snap, tool interactions (Razor/Trim/Text)
  Panels.cpp       media pool, properties inspector, preview (text+transitions), file browser
  Theme.cpp        dark modern theme
external/imgui/    vendored Dear ImGui 1.91.5 + SDL2/OpenGL3 backends
assets/fonts/      Roboto Medium (Apache 2.0) — loaded at 17px (UI), 48px (subtitles), 96px (titles)
.github/           CI: Windows + Linux builds, auto-repair, continuous release
```

## License

Project code: MIT (see `LICENSE`). Vendored third-party libraries keep their own licenses — see `THIRD_PARTY_NOTICES.md`.
CI Windows binaries link GPL-enabled FFmpeg shared builds; Linux binaries use the distribution's FFmpeg packages.

## Roadmap

- Export/render timeline to file
- Hardware-accelerated decode, threaded decode pool
- Keyframes for volume/opacity
- Additional transitions (wipe, slide, push)
- Text animations (typewriter, fade-in-word)
