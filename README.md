# Video Editor Pro 2026

A professional video editing application built with C++ and Qt.

## Features

- **Multi-track editing**: Support for video, audio, and image tracks
- **Timeline interface**: Professional timeline with playback controls
- **Media import**: Import video, audio, and image files
- **Track controls**: 
  - Lock/unlock tracks
  - Show/hide video tracks
  - Mute/unmute audio tracks
- **Properties panel**: Edit track properties including:
  - Timing (start time, duration)
  - Transform (scale, rotation)
  - Appearance (opacity, volume)
- **Cross-platform**: Works on Windows, Linux, and macOS
- **Dark theme**: Modern dark UI for comfortable editing

## Building

### Prerequisites

- CMake 3.16 or higher
- C++17 compatible compiler
- Qt 5.15+ or Qt 6.x with Multimedia module

### Windows

```bash
# Install Qt with Multimedia module
# Then run:
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

### Linux (Ubuntu/Debian)

```bash
sudo apt-get install qt6-base-dev qt6-multimedia-dev cmake g++ make
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

### macOS

```bash
brew install qt@6 cmake
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

## Project Structure

```
VideoEditor/
├── src/                    # Source files
│   ├── main.cpp           # Application entry point
│   ├── mainwindow.cpp     # Main window implementation
│   ├── timeline.cpp       # Timeline widget
│   ├── track.cpp          # Track widget
│   ├── mediaplayer.cpp    # Media player
│   ├── videowidget.cpp    # Video preview widget
│   └── propertiespanel.cpp # Properties panel
├── include/                # Header files
│   ├── mainwindow.h
│   ├── timeline.h
│   ├── track.h
│   ├── mediaplayer.h
│   ├── videowidget.h
│   └── propertiespanel.h
├── .github/workflows/      # GitHub Actions CI/CD
│   └── build.yml
├── CMakeLists.txt          # Build configuration
└── README.md               # This file
```

## Usage

1. **Import Media**: Click File → Import Media or use Ctrl+Shift+I
2. **Add to Timeline**: Imported media automatically creates tracks
3. **Playback**: Use the play/pause/stop buttons in the timeline
4. **Edit Properties**: Click on a track to edit its properties
5. **Export**: File → Export Video (coming soon)

## Keyboard Shortcuts

- `Ctrl+N`: New Project
- `Ctrl+O`: Open Project
- `Ctrl+S`: Save Project
- `Ctrl+Shift+I`: Import Media
- `Ctrl+Shift+E`: Export Video
- `Ctrl+Q`: Quit

## GitHub Actions

This project uses GitHub Actions for continuous integration:

- Automatic builds on every push
- Builds for Windows, Linux, and macOS
- Executable artifacts uploaded for download
- Automatic failure notification

## License

This project is provided as-is for educational purposes.

## Contributing

Contributions are welcome! Please feel free to submit issues and pull requests.

## Version

1.0.0 - Initial Release

---

© 2026 Video Editor Team
