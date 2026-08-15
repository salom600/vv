// Media.h - media probing, decoding and preview helpers (FFmpeg backed)
#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

// Forward declarations of FFmpeg C structs (keeps FFmpeg headers out of here)
struct AVFormatContext;
struct AVCodecContext;
struct AVFrame;
struct AVPacket;
struct SwsContext;
struct AVStream;

enum class MediaKind { Video, Image, Audio };

// On-demand video/image decoder. Used only from the UI thread.
class VideoDecoder {
public:
    VideoDecoder() = default;
    ~VideoDecoder();
    VideoDecoder(const VideoDecoder&) = delete;
    VideoDecoder& operator=(const VideoDecoder&) = delete;

    bool open(const std::string& path, int videoStreamIndex);
    // Returns RGBA pixels covering source time t (seconds) or nullptr on failure.
    const uint8_t* frameAt(double t, int& w, int& h);

    bool ok() const { return m_ok; }
    int width() const { return m_w; }
    int height() const { return m_h; }
    double duration() const { return m_duration; }

private:
    void close();

    bool m_ok = false;
    bool m_isImage = false;
    AVFormatContext* m_fmt = nullptr;
    AVCodecContext* m_ctx = nullptr;
    AVFrame* m_frame = nullptr;
    AVPacket* m_pkt = nullptr;
    SwsContext* m_sws = nullptr;
    AVStream* m_stream = nullptr;
    int m_streamIdx = -1;
    int m_w = 0, m_h = 0;
    double m_duration = 0.0;
    std::vector<uint8_t> m_rgba;
    bool m_cachedValid = false;
    double m_cachedT = -1e9;
    double m_lastDecodedT = -1e9;
    bool m_eof = false;
};

// An imported media asset.
struct MediaFile {
    std::string path;   // absolute path (also the identity key)
    std::string name;   // display name
    MediaKind kind = MediaKind::Video;
    double duration = 0.0;  // seconds (0 for images)
    int width = 0, height = 0;
    bool hasAudio = false;
    int videoStreamIdx = -1;
    std::string error;      // non-empty when the file could not be fully loaded

    // Audio: 48 kHz interleaved stereo S16, capped at kMaxAudioSeconds.
    static constexpr int kSampleRate = 48000;
    static constexpr int kChannels = 2;
    static constexpr double kMaxAudioSeconds = 600.0;
    std::shared_ptr<std::vector<int16_t>> audio;  // null when no usable audio
    std::vector<float> peaks;                     // normalized 0..1 waveform buckets

    // Video preview state (UI thread only)
    std::unique_ptr<VideoDecoder> decoder;
    unsigned int tex = 0;   // GL texture id
    int texW = 0, texH = 0;

    bool isVideoOrImage() const { return kind != MediaKind::Audio; }
    double defaultClipDuration() const { return kind == MediaKind::Image ? 5.0 : duration; }
};

// Probes + preloads a media file. Always returns a valid MediaFile; on failure
// the 'error' member explains the problem (never throws, never returns null).
std::shared_ptr<MediaFile> ProbeMediaFile(const std::string& path);

// Returns a GL texture with the frame of 'm' at source time t (UI thread).
// Creates/updates the texture as needed. Returns 0 if no frame is available.
unsigned int GetMediaTexture(MediaFile& m, double sourceT);

const char* MediaKindName(MediaKind k);
