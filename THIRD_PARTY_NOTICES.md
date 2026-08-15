# Third-party components

VV Edit vendors or links the following third-party software. Each keeps its own license.

## Dear ImGui (vendored)
- Location: `external/imgui/`
- License: MIT — https://github.com/ocornut/imgui/blob/master/LICENSE.txt
- Version: 1.91.5

## Roboto Medium font (vendored)
- Location: `assets/fonts/Roboto-Medium.ttf`
- License: Apache License 2.0 — https://www.apache.org/licenses/LICENSE-2.0

## SDL2 (linked, not vendored)
- License: zlib — https://www.libsdl.org/license.php
- Windows CI builds download official SDL2 development packages.

## FFmpeg (linked, not vendored)
- License: LGPL 2.1+ / GPL (depending on build configuration) — https://ffmpeg.org/legal.html
- Windows CI builds use BtbN's win64 **GPL-shared** builds; the resulting binaries
  therefore fall under GPL terms for redistribution. FFmpeg source code is
  available at https://ffmpeg.org and https://github.com/BtbN/FFmpeg-Builds.
- Linux builds link the distribution's FFmpeg packages.
- FFmpeg incorporates code from several projects; see its legal page for details.
