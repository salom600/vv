# VV Edit — Modern Video Editor

[![Build](https://github.com/salom600/vv/actions/workflows/build.yml/badge.svg)](https://github.com/salom600/vv/actions/workflows/build.yml)

A fast, modern, multi-track **video editing program written entirely in C++17**, for **Windows** and **Linux**.
Built with **SDL2** (windowing/audio), **Dear ImGui** (GPU-accelerated UI) and **FFmpeg** (decode of video/audio/images).

![layout](https://img.shields.io/badge/layout-media%20%E2%86%92%20preview%20%E2%86%92%20timeline-blue)

```
+--------------------------------------------------------------+
| File  Edit  Help                    VV Edit                   |
+----------+----------------------------------------+----------+
| MEDIA    |              PREVIEW                   | PROPERT. |
| POOL     |         (video preview +               | clip:    |
|          |          transport controls)           | position|
| import   |                                        | duration|
| list ... |  |<  <<  Play  >>  >|   00:00:00       | volume  |
+----------+----------------------------------------+ opacity |
| TRACKS   | RULER  00:01  00:02  00:03  00:04 ...  |          |
| V1 L V M | [====clip====]      [==clip==]         |          |
| A1 L M   | [~~~~wave~~~~]              [~wave~]   |          |
+----------+----------------------------------------+----------+
```

## Features

- **Media import** — video (mp4/mov/mkv/webm/...), audio (mp3/wav/ogg/flac/...), images (png/jpg/webp/...) — via the built-in file browser **or drag & drop** onto the window.
- **Multi-track timeline** — unlimited video and audio tracks, add/remove freely.
- **Track controls** — per-track **lock** (protect from edits), **video output toggle** (eye), **mute**.
- **Clip editing** — move, drag between tracks, trim edges, duplicate, delete, snapping to clip edges & playhead (Alt to bypass), zoom with Ctrl+wheel.
- **Preview player** — realtime video preview with transport (go to start/end, ±1s, play/pause), timecode display.
- **Audio playback** — real-time mixing of all audible clips with per-clip volume and master volume.
- **Properties inspector** — click any clip to edit position, duration, in-point, volume, opacity; click a track header to inspect the track.
- **Projects** — save/load `.vvproj` (JSON) projects; missing media is flagged safely, never crashes.
- **Undo/Redo** — Ctrl+Z / Ctrl+Y across all timeline edits.
- **Robust by design** — every FFmpeg/SDL call is checked, errors surface in the UI, the frame loop recovers from exceptions ("like a wall").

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

## Project layout

```
src/
  main.cpp         window/context/main loop (SDL2 + OpenGL)
  App.h/.cpp       editor state, layout, menus, transport, undo
  Media.h/.cpp     FFmpeg probing, video decode, audio preload, GL textures
  Project.h/.cpp   tracks/clips model + JSON project save/load
  AudioEngine.*    SDL audio device + realtime timeline mixer
  Timeline.cpp     ruler, track headers, clip drag/trim/snap interactions
  Panels.cpp       media pool, properties inspector, preview, file browser
  Theme.cpp        dark modern theme
external/imgui/    vendored Dear ImGui 1.91.5 + SDL2/OpenGL3 backends
assets/fonts/      Roboto Medium (Apache 2.0)
.github/           CI: Windows + Linux builds, artifacts, continuous release
```

## License

Project code: MIT (see `LICENSE`). Vendored third-party libraries keep their own licenses — see `THIRD_PARTY_NOTICES.md`.
CI Windows binaries link GPL-enabled FFmpeg shared builds; Linux binaries use the distribution's FFmpeg packages.

## Roadmap

- Export/render timeline to file
- Clip splitting at playhead, transitions, text overlays
- Hardware-accelerated decode, threaded decode pool
- Keyframes for volume/opacity
