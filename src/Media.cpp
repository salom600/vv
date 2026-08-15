// Media.cpp - FFmpeg probing, video decode, audio preload, GL textures
#include "Media.h"

#include <algorithm>
#include <cmath>

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/imgutils.h>
#include <libavutil/opt.h>
#include <libswresample/swresample.h>
#include <libswscale/swscale.h>
}

#ifdef _WIN32
// On Windows, GL/gl.h requires windows.h to be included first for WINGDIAPI/APIENTRY macros
// NOMINMAX prevents windows.h from defining min/max macros that conflict with std::min/std::max
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <GL/gl.h>
#else
#include <GL/gl.h>
#endif

#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x812F
#endif

const char* MediaKindName(MediaKind k) {
    switch (k) {
        case MediaKind::Video: return "Video";
        case MediaKind::Image: return "Image";
        case MediaKind::Audio: return "Audio";
    }
    return "Media";
}

static bool IsImageCodec(AVCodecID id) {
    switch (id) {
        case AV_CODEC_ID_MJPEG:
        case AV_CODEC_ID_PNG:
        case AV_CODEC_ID_BMP:
        case AV_CODEC_ID_TIFF:
        case AV_CODEC_ID_WEBP:
        case AV_CODEC_ID_JPEGXL:
        case AV_CODEC_ID_JPEGLS:
        case AV_CODEC_ID_GIF:
            return true;
        default:
            return false;
    }
}

// --------------------------------------------------------------------------
// VideoDecoder
// --------------------------------------------------------------------------

VideoDecoder::~VideoDecoder() { close(); }

void VideoDecoder::close() {
    if (m_sws) {
        sws_freeContext(m_sws);
        m_sws = nullptr;
    }
    if (m_pkt) {
        av_packet_free(&m_pkt);
        m_pkt = nullptr;
    }
    if (m_frame) {
        av_frame_free(&m_frame);
        m_frame = nullptr;
    }
    if (m_ctx) {
        avcodec_free_context(&m_ctx);
        m_ctx = nullptr;
    }
    if (m_fmt) {
        avformat_close_input(&m_fmt);
        m_fmt = nullptr;
    }
    m_ok = false;
}

bool VideoDecoder::open(const std::string& path, int videoStreamIndex) {
    close();
    if (videoStreamIndex < 0) return false;

    if (avformat_open_input(&m_fmt, path.c_str(), nullptr, nullptr) < 0) return false;
    if (avformat_find_stream_info(m_fmt, nullptr) < 0) {
        close();
        return false;
    }
    if (videoStreamIndex >= (int)m_fmt->nb_streams) {
        close();
        return false;
    }

    m_streamIdx = videoStreamIndex;
    m_stream = m_fmt->streams[videoStreamIndex];
    const AVCodecParameters* par = m_stream->codecpar;
    const AVCodec* codec = avcodec_find_decoder(par->codec_id);
    if (!codec) {
        close();
        return false;
    }
    m_ctx = avcodec_alloc_context3(codec);
    if (!m_ctx) {
        close();
        return false;
    }
    if (avcodec_parameters_to_context(m_ctx, par) < 0) {
        close();
        return false;
    }
    if (avcodec_open2(m_ctx, codec, nullptr) < 0) {
        close();
        return false;
    }

    m_frame = av_frame_alloc();
    m_pkt = av_packet_alloc();
    if (!m_frame || !m_pkt) {
        close();
        return false;
    }

    m_w = par->width > 0 ? par->width : 640;
    m_h = par->height > 0 ? par->height : 360;
    m_duration = 0.0;
    if (m_fmt->duration > 0)
        m_duration = m_fmt->duration / (double)AV_TIME_BASE;
    else if (m_stream->duration > 0)
        m_duration = m_stream->duration * av_q2d(m_stream->time_base);

    m_isImage = IsImageCodec(par->codec_id) || m_duration <= 0.0;
    m_cachedValid = false;
    m_cachedT = -1e9;
    m_lastDecodedT = -1e9;
    m_eof = false;
    m_ok = true;
    return true;
}

const uint8_t* VideoDecoder::frameAt(double t, int& w, int& h) {
    w = m_w;
    h = m_h;
    if (!m_ok) return nullptr;
    if (t < 0.0) t = 0.0;

    if (m_isImage) {
        if (m_cachedValid) return m_rgba.data();
        t = 0.0;
    } else if (m_cachedValid && std::fabs(t - m_cachedT) < 0.001) {
        return m_rgba.data();
    }

    // Decide whether a seek is required (scrub backwards or a big jump forward).
    bool needSeek = !m_isImage && (t < m_lastDecodedT - 0.05 || t > m_lastDecodedT + 2.0);
    if (needSeek) {
        int64_t ts = (int64_t)(t * (double)AV_TIME_BASE);
        if (av_seek_frame(m_fmt, -1, ts, AVSEEK_FLAG_BACKWARD) >= 0) {
            avcodec_flush_buffers(m_ctx);
            m_lastDecodedT = -1e9;
            m_eof = false;
        }
    }

    const double tb = av_q2d(m_stream->time_base);
    double frameDur = 0.04;
    if (m_stream->avg_frame_rate.den != 0 && m_stream->avg_frame_rate.num > 0)
        frameDur = av_q2d(m_stream->avg_frame_rate) > 0.0 ? 1.0 / av_q2d(m_stream->avg_frame_rate) : 0.04;

    for (int guard = 0; guard < 4000; ++guard) {
        int r = avcodec_receive_frame(m_ctx, m_frame);
        if (r == 0) {
            int64_t ts = m_frame->best_effort_timestamp;
            if (ts == AV_NOPTS_VALUE) ts = m_frame->pts;
            double ft = (ts == AV_NOPTS_VALUE) ? m_lastDecodedT + frameDur : ts * tb;
            double fd = (m_frame->duration > 0) ? m_frame->duration * tb : frameDur;
            m_lastDecodedT = ft;

            bool covers = m_isImage || (ft + fd > t) ;
            if (covers || m_eof) {
                // Convert this frame to RGBA.
                int fw = m_frame->width > 0 ? m_frame->width : m_w;
                int fh = m_frame->height > 0 ? m_frame->height : m_h;
                m_sws = sws_getCachedContext(m_sws, fw, fh, (AVPixelFormat)m_frame->format,
                                             m_w, m_h, AV_PIX_FMT_RGBA, SWS_BILINEAR,
                                             nullptr, nullptr, nullptr);
                if (!m_sws) {
                    av_frame_unref(m_frame);
                    return m_cachedValid ? m_rgba.data() : nullptr;
                }
                m_rgba.resize((size_t)m_w * m_h * 4);
                uint8_t* dst[4] = {m_rgba.data(), nullptr, nullptr, nullptr};
                int dstStride[4] = {m_w * 4, 0, 0, 0};
                sws_scale(m_sws, m_frame->data, m_frame->linesize, 0, fh, dst, dstStride);
                m_cachedValid = true;
                m_cachedT = ft;
                av_frame_unref(m_frame);
                w = m_w;
                h = m_h;
                return m_rgba.data();
            }
            av_frame_unref(m_frame);
            continue;
        }
        if (r == AVERROR_EOF) break;
        if (r != AVERROR(EAGAIN)) break;  // decoder error: bail out gracefully

        // Feed more input.
        if (m_eof) break;
        int rr = av_read_frame(m_fmt, m_pkt);
        if (rr < 0) {
            avcodec_send_packet(m_ctx, nullptr);  // enter draining mode
            m_eof = true;
        } else if (m_pkt->stream_index == m_streamIdx) {
            if (avcodec_send_packet(m_ctx, m_pkt) < 0) {
                av_packet_unref(m_pkt);
                break;
            }
            av_packet_unref(m_pkt);
        } else {
            av_packet_unref(m_pkt);
        }
    }

    // Keep showing the last known frame (freeze) when we cannot get a better one.
    return m_cachedValid ? m_rgba.data() : nullptr;
}

// --------------------------------------------------------------------------
// Audio preload
// --------------------------------------------------------------------------

static void PreloadAudio(const std::string& path, int audioStreamIdx,
                         std::shared_ptr<std::vector<int16_t>>& out,
                         std::vector<float>& peaks) {
    out = nullptr;
    peaks.clear();
    if (audioStreamIdx < 0) return;

    AVFormatContext* fmt = nullptr;
    if (avformat_open_input(&fmt, path.c_str(), nullptr, nullptr) < 0) return;
    if (avformat_find_stream_info(fmt, nullptr) < 0) {
        avformat_close_input(&fmt);
        return;
    }
    if (audioStreamIdx >= (int)fmt->nb_streams) {
        avformat_close_input(&fmt);
        return;
    }

    AVStream* st = fmt->streams[audioStreamIdx];
    const AVCodec* codec = avcodec_find_decoder(st->codecpar->codec_id);
    if (!codec) {
        avformat_close_input(&fmt);
        return;
    }
    AVCodecContext* ctx = avcodec_alloc_context3(codec);
    if (!ctx) {
        avformat_close_input(&fmt);
        return;
    }
    if (avcodec_parameters_to_context(ctx, st->codecpar) < 0 || avcodec_open2(ctx, codec, nullptr) < 0) {
        avcodec_free_context(&ctx);
        avformat_close_input(&fmt);
        return;
    }

    AVChannelLayout outLayout;
    av_channel_layout_default(&outLayout, 2);
    AVChannelLayout inLayout;
    av_channel_layout_copy(&inLayout, &ctx->ch_layout);
    int inRate = ctx->sample_rate > 0 ? ctx->sample_rate : 48000;

    SwrContext* swr = nullptr;
    if (swr_alloc_set_opts2(&swr, &outLayout, AV_SAMPLE_FMT_S16, MediaFile::kSampleRate,
                            &inLayout, (AVSampleFormat)ctx->sample_fmt, inRate,
                            0, nullptr) < 0) {
        avcodec_free_context(&ctx);
        avformat_close_input(&fmt);
        return;
    }
    swr_init(swr);

    AVFrame* frame = av_frame_alloc();
    AVPacket* pkt = av_packet_alloc();
    auto pcm = std::make_shared<std::vector<int16_t>>();
    pcm->reserve((size_t)(MediaFile::kSampleRate * MediaFile::kChannels * 8));

    const size_t capSamples = (size_t)(MediaFile::kMaxAudioSeconds * MediaFile::kSampleRate *
                                       MediaFile::kChannels);
    int16_t tmp[49152];  // scratch: 16384 stereo frames

    bool done = false;
    while (!done) {
        int r = avcodec_receive_frame(ctx, frame);
        if (r == 0) {
            int maxOut = (int)(sizeof(tmp) / sizeof(tmp[0]) / MediaFile::kChannels);
            uint8_t* outPtr = (uint8_t*)tmp;
            int n = swr_convert(swr, &outPtr, maxOut,
                                (const uint8_t**)frame->extended_data, frame->nb_samples);
            av_frame_unref(frame);
            if (n > 0) {
                size_t room = capSamples > pcm->size() ? capSamples - pcm->size() : 0;
                size_t take = std::min((size_t)n * MediaFile::kChannels, room);
                size_t takeSamples = take - take % MediaFile::kChannels;
                pcm->insert(pcm->end(), tmp, tmp + takeSamples);
                if (pcm->size() >= capSamples) done = true;
            }
            continue;
        }
        if (r == AVERROR_EOF) break;
        if (r != AVERROR(EAGAIN)) break;
        if (done) break;
        int rr = av_read_frame(fmt, pkt);
        if (rr < 0) {
            avcodec_send_packet(ctx, nullptr);
        } else if (pkt->stream_index == audioStreamIdx) {
            avcodec_send_packet(ctx, pkt);
            av_packet_unref(pkt);
        } else {
            av_packet_unref(pkt);
        }
    }

    av_frame_free(&frame);
    av_packet_free(&pkt);
    swr_free(&swr);
    av_channel_layout_uninit(&inLayout);
    av_channel_layout_uninit(&outLayout);
    avcodec_free_context(&ctx);
    avformat_close_input(&fmt);

    if (pcm->size() >= MediaFile::kChannels * 16) {
        // Build ~1200 peak buckets for waveform drawing.
        const size_t kPeaks = 1200;
        peaks.resize(kPeaks, 0.0f);
        size_t total = pcm->size();
        size_t bucket = total / kPeaks;
        if (bucket == 0) {
            bucket = 1;
            peaks.resize(total);
        }
        for (size_t i = 0; i < peaks.size(); ++i) {
            int16_t mx = 0;
            size_t begin = i * bucket;
            size_t end = std::min(begin + bucket, total);
            for (size_t j = begin; j < end; ++j) {
                int16_t v = (*pcm)[j];
                if (v < 0) v = (int16_t)-v;
                if (v > mx) mx = v;
            }
            peaks[i] = mx / 32768.0f;
        }
        float peakMax = 0.0f;
        for (float v : peaks) peakMax = std::max(peakMax, v);
        if (peakMax > 0.001f)
            for (float& v : peaks) v = std::min(1.0f, v / peakMax);
        out = std::move(pcm);
    }
}

// --------------------------------------------------------------------------
// Probe
// --------------------------------------------------------------------------

std::shared_ptr<MediaFile> ProbeMediaFile(const std::string& path) {
    auto m = std::make_shared<MediaFile>();
    m->path = path;
    m->name = path;
    size_t slash = path.find_last_of("/\\");
    if (slash != std::string::npos) m->name = path.substr(slash + 1);
    m->kind = MediaKind::Video;

    AVFormatContext* fmt = nullptr;
    if (avformat_open_input(&fmt, path.c_str(), nullptr, nullptr) < 0) {
        m->kind = MediaKind::Video;
        m->error = "Could not open file (unsupported format or missing file)";
        m->duration = 5.0;
        m->width = 640;
        m->height = 360;
        return m;
    }
    avformat_find_stream_info(fmt, nullptr);

    int vsi = av_find_best_stream(fmt, AVMEDIA_TYPE_VIDEO, -1, -1, nullptr, 0);
    int asi = av_find_best_stream(fmt, AVMEDIA_TYPE_AUDIO, -1, -1, nullptr, 0);

    double dur = 0.0;
    if (fmt->duration > 0)
        dur = fmt->duration / (double)AV_TIME_BASE;
    else if (vsi >= 0 && fmt->streams[vsi]->duration > 0)
        dur = fmt->streams[vsi]->duration * av_q2d(fmt->streams[vsi]->time_base);
    else if (asi >= 0 && fmt->streams[asi]->duration > 0)
        dur = fmt->streams[asi]->duration * av_q2d(fmt->streams[asi]->time_base);

    if (vsi >= 0) {
        const AVCodecParameters* par = fmt->streams[vsi]->codecpar;
        m->width = par->width;
        m->height = par->height;
        m->videoStreamIdx = vsi;
        m->kind = (IsImageCodec(par->codec_id) || dur <= 0.0) ? MediaKind::Image
                                                              : MediaKind::Video;
        if (m->width <= 0 || m->height <= 0) {
            m->width = 640;
            m->height = 360;
        }
    } else if (asi >= 0) {
        m->kind = MediaKind::Audio;
        m->width = 0;
        m->height = 0;
    } else {
        m->error = "No decodable video or audio stream found";
        m->duration = 5.0;
        avformat_close_input(&fmt);
        return m;
    }

    m->duration = dur > 0.0 ? dur : 0.0;
    m->hasAudio = (asi >= 0);

    if (asi >= 0) {
        std::shared_ptr<std::vector<int16_t>> pcm;
        std::vector<float> peaks;
        PreloadAudio(path, asi, pcm, peaks);
        if (pcm) {
            m->audio = pcm;
            m->peaks = std::move(peaks);
        }
        if (m->kind == MediaKind::Audio && !pcm)
            m->error = "Audio stream could not be decoded (unsupported codec)";
    }

    avformat_close_input(&fmt);
    return m;
}

// --------------------------------------------------------------------------
// GL texture helper
// --------------------------------------------------------------------------

unsigned int GetMediaTexture(MediaFile& m, double sourceT) {
    if (!m.isVideoOrImage()) return 0;
    if (!m.decoder) {
        m.decoder = std::make_unique<VideoDecoder>();
        if (!m.decoder->open(m.path, m.videoStreamIdx)) {
            m.error = m.error.empty() ? "Video decoder could not be opened" : m.error;
            m.decoder.reset();
            return m.tex;  // keep last texture if any
        }
    }
    int w = 0, h = 0;
    const uint8_t* px = m.decoder->frameAt(sourceT, w, h);
    if (!px || w <= 0 || h <= 0) return m.tex;

    if (m.tex == 0) {
        glGenTextures(1, &m.tex);
        glBindTexture(GL_TEXTURE_2D, m.tex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, px);
        m.texW = w;
        m.texH = h;
    } else if (m.texW == w && m.texH == h) {
        glBindTexture(GL_TEXTURE_2D, m.tex);
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, px);
    } else {
        glBindTexture(GL_TEXTURE_2D, m.tex);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, px);
        m.texW = w;
        m.texH = h;
    }
    return m.tex;
}
