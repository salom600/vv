// AudioEngine.h - realtime timeline audio playback through SDL
#pragma once

#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include <vector>

#include <SDL.h>

struct MediaFile;
struct Project;

struct AudioSource {
    std::shared_ptr<std::vector<int16_t>> pcm;  // 48 kHz stereo S16
    double clipStart = 0.0;
    double clipDur = 0.0;
    double inPoint = 0.0;
    double volume = 1.0;
};

class AudioEngine {
public:
    bool init();
    void shutdown();

    void play(double timelinePos);  // start/resume playback at position
    void pause();
    bool playing() const { return m_playing.load(); }
    void setMasterVolume(float v) { m_master.store(v); }
    float masterVolume() const { return m_master.load(); }

    // Rebuilds the mixing source list from the current project state.
    void rebuildSources(const Project& project);

private:
    static void SDLCALL mixCallback(void* user, Uint8* stream, int len);
    void mix(Uint8* stream, int len);

    SDL_AudioDeviceID m_dev = 0;
    std::atomic<bool> m_playing{false};
    std::atomic<int64_t> m_seekReq{-1};  // requested position in samples (stereo interleaved)
    std::atomic<float> m_master{1.0f};
    int64_t m_pos = 0;  // current position in samples (audio thread only)

    std::mutex m_mtx;
    std::vector<AudioSource> m_sources;
};
