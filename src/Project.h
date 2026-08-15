// Project.h - data model: tracks and clips
#pragma once

#include <memory>
#include <string>
#include <vector>

#include "Media.h"

enum class TrackType { Video = 0, Audio = 1 };

enum class TextPosition { Center = 0, Top = 1, Bottom = 2, TopLeft = 3, BottomLeft = 4 };

struct Clip {
    int id = 0;
    std::string mediaPath;
    std::shared_ptr<MediaFile> media;  // resolved from the media pool
    bool missing = false;
    double start = 0.0;     // timeline position (seconds)
    double duration = 5.0;  // timeline length (seconds)
    double inPoint = 0.0;   // source offset (seconds)
    double volume = 1.0;    // 0..2
    double opacity = 1.0;   // 0..1

    // --- Text clip support (Type Tool) ---
    bool isText = false;
    std::string text;                          // UTF-8 text content
    float fontSize = 48.0f;                    // pixels at 1080p reference
    unsigned int textColor = 0xFFFFFFFF;       // RGBA (big-endian: R<<24 | G<<16 | B<<8 | A)
    unsigned int bgColor = 0x00000000;         // background color (0 = transparent)
    int textPos = (int)TextPosition::Center;   // TextPosition enum value

    // --- Transitions (Cross Dissolve) ---
    double transitionIn = 0.0;   // fade-in duration in seconds (0 = none)
    double transitionOut = 0.0;  // fade-out duration in seconds (0 = none)
};

struct Track {
    int id = 0;
    TrackType type = TrackType::Video;
    std::string name;
    bool locked = false;  // editing protected
    bool hidden = false;  // video output toggled off (eye)
    bool muted = false;   // audio output toggled off
    std::vector<Clip> clips;

    bool acceptsMedia(const std::shared_ptr<MediaFile>& m) const;
};

struct Project {
    std::string name = "Untitled Project";
    double fps = 30.0;
    std::vector<Track> tracks;
    int nextClipId = 1;
    int nextTrackId = 1;

    double duration() const;
    int trackIndexById(int trackId) const;
    Clip* findClip(int clipId, int* trackIdx = nullptr);
    void sortClips();
    void ensureDefaultTracks();
    int addTrack(TrackType type);
};

// JSON project save/load (hand-rolled, tolerant of unknown fields).
bool SaveProject(const Project& p, const std::string& path, std::string& err);
bool LoadProject(Project& p, std::vector<std::shared_ptr<MediaFile>>& mediaPool,
                 const std::string& path, std::string& err);
