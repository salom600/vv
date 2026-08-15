// AudioEngine.cpp - SDL audio device + timeline mixing callback
#include "AudioEngine.h"

#include <algorithm>

#include "Project.h"

static constexpr int kRate = MediaFile::kSampleRate;
static constexpr int kCh = MediaFile::kChannels;

bool AudioEngine::init() {
    SDL_AudioSpec want{}, have{};
    want.freq = kRate;
    want.format = AUDIO_S16SYS;
    want.channels = kCh;
    want.samples = 1024;
    want.callback = &AudioEngine::mixCallback;
    want.userdata = this;
    m_dev = SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0);
    if (m_dev == 0) return false;
    SDL_PauseAudioDevice(m_dev, 1);  // start paused
    return true;
}

void AudioEngine::shutdown() {
    if (m_dev) {
        SDL_PauseAudioDevice(m_dev, 1);
        SDL_CloseAudioDevice(m_dev);
        m_dev = 0;
    }
    std::lock_guard<std::mutex> lk(m_mtx);
    m_sources.clear();
}

void AudioEngine::play(double timelinePos) {
    if (m_dev == 0) {
        m_playing.store(false);
        return;
    }
    m_seekReq.store((int64_t)(timelinePos * kRate) * kCh);
    m_playing.store(true);
    SDL_PauseAudioDevice(m_dev, 0);
}

void AudioEngine::pause() {
    m_playing.store(false);
    if (m_dev) SDL_PauseAudioDevice(m_dev, 1);
}

void AudioEngine::rebuildSources(const Project& project) {
    std::vector<AudioSource> src;
    for (const Track& t : project.tracks) {
        if (t.muted) continue;  // muted track: audio off
        for (const Clip& c : t.clips) {
            if (!c.media || c.missing || !c.media->audio) continue;
            if (c.volume <= 0.001) continue;
            if (c.duration <= 0.01) continue;
            AudioSource s;
            s.pcm = c.media->audio;
            s.clipStart = c.start;
            s.clipDur = c.duration;
            s.inPoint = c.inPoint;
            s.volume = c.volume;
            src.push_back(std::move(s));
        }
    }
    std::lock_guard<std::mutex> lk(m_mtx);
    m_sources = std::move(src);
}

void AudioEngine::mixCallback(void* user, Uint8* stream, int len) {
    AudioEngine* self = (AudioEngine*)user;
    if (!self) return;
    memset(stream, 0, (size_t)len);
    if (!self->m_playing.load()) {
        return;
    }
    self->mix(stream, len);
}

void AudioEngine::mix(Uint8* stream, int len) {
    int64_t seek = m_seekReq.exchange(-1);
    if (seek >= 0) m_pos = seek;

    const int64_t totalSamples = (int64_t)len / 2;  // in int16 samples
    const int64_t posEnd = m_pos + totalSamples;
    const float master = m_master.load();

    std::lock_guard<std::mutex> lk(m_mtx);
    for (const AudioSource& s : m_sources) {
        if (!s.pcm || s.pcm->empty()) continue;
        const int64_t clipBegin = (int64_t)(s.clipStart * kRate) * kCh;
        const int64_t clipEnd = (int64_t)((s.clipStart + s.clipDur) * kRate) * kCh;
        const int64_t a = std::max(m_pos, clipBegin);
        const int64_t b = std::min(posEnd, clipEnd);
        if (b <= a) continue;

        const int64_t srcOffset =
            a - clipBegin + (int64_t)(s.inPoint * kRate) * kCh;  // samples into source
        const std::vector<int16_t>& pcm = *s.pcm;
        if (srcOffset < 0 || (size_t)srcOffset >= pcm.size()) continue;

        int64_t count = b - a;  // samples to mix
        if ((size_t)(srcOffset + count) > pcm.size())
            count = (int64_t)pcm.size() - srcOffset;
        if (count <= 0) continue;

        int vol = (int)(master * (float)s.volume * 128.0f);
        if (vol <= 0) continue;
        if (vol > 128) vol = 128;

        const Uint8* src = (const Uint8*)(pcm.data() + srcOffset);
        Uint8* dst = stream + (size_t)(a - m_pos) * 2;
        SDL_MixAudioFormat(dst, src, AUDIO_S16SYS, (Uint32)(count * 2), (Uint8)vol);
    }

    m_pos = posEnd;
}
