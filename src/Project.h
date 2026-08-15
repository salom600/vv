// Project.h - data model: tracks and clips
#pragma once

#include <memory>
#include <string>
#include <vector>

#include "Media.h"

enum class TrackType { Video = 0, Audio = 1 };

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
