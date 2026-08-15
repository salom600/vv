// Project.cpp - track/clip helpers and tolerant JSON save/load
#include "Project.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

// --------------------------------------------------------------------------
// Model helpers
// --------------------------------------------------------------------------

bool Track::acceptsMedia(const std::shared_ptr<MediaFile>& m) const {
    if (!m || locked) return false;
    if (type == TrackType::Video) return m->isVideoOrImage();
    return m->kind == MediaKind::Audio || m->hasAudio;
}

double Project::duration() const {
    double end = 0.0;
    for (const Track& t : tracks)
        for (const Clip& c : t.clips) end = std::max(end, c.start + c.duration);
    return end;
}

int Project::trackIndexById(int trackId) const {
    for (size_t i = 0; i < tracks.size(); ++i)
        if (tracks[i].id == trackId) return (int)i;
    return -1;
}

Clip* Project::findClip(int clipId, int* trackIdx) {
    for (size_t i = 0; i < tracks.size(); ++i) {
        for (Clip& c : tracks[i].clips) {
            if (c.id == clipId) {
                if (trackIdx) *trackIdx = (int)i;
                return &c;
            }
        }
    }
    return nullptr;
}

void Project::sortClips() {
    for (Track& t : tracks)
        std::stable_sort(t.clips.begin(), t.clips.end(),
                         [](const Clip& a, const Clip& b) { return a.start < b.start; });
    int mx = 0;
    for (const Track& t : tracks)
        for (const Clip& c : t.clips) mx = std::max(mx, c.id);
    nextClipId = std::max(nextClipId, mx + 1);
    int mt = 0;
    for (const Track& t : tracks) mt = std::max(mt, t.id);
    nextTrackId = std::max(nextTrackId, mt + 1);
}

int Project::addTrack(TrackType type) {
    Track t;
    t.id = nextTrackId++;
    t.type = type;
    int vcount = 0, acount = 0;
    for (const Track& x : tracks) {
        if (x.type == TrackType::Video) ++vcount;
        else ++acount;
    }
    if (type == TrackType::Video) {
        t.name = "V" + std::to_string(vcount + 1);
        tracks.insert(tracks.begin(), t);  // video tracks on top
    } else {
        t.name = "A" + std::to_string(acount + 1);
        tracks.push_back(t);
    }
    return t.id;
}

void Project::ensureDefaultTracks() {
    if (!tracks.empty()) return;
    addTrack(TrackType::Video);
    addTrack(TrackType::Audio);
}

// --------------------------------------------------------------------------
// Minimal JSON (writer + recursive descent parser)
// --------------------------------------------------------------------------

namespace {

struct JValue {
    enum class T { Null, Bool, Num, Str, Arr, Obj } t = T::Null;
    bool b = false;
    double num = 0.0;
    std::string str;
    std::vector<JValue> arr;
    std::vector<std::pair<std::string, JValue>> obj;

    const JValue* find(const char* key) const {
        if (t != T::Obj) return nullptr;
        for (const auto& kv : obj)
            if (kv.first == key) return &kv.second;
        return nullptr;
    }
};

void EscapeTo(std::string& out, const std::string& s) {
    out += '"';
    for (char ch : s) {
        unsigned char c = (unsigned char)ch;
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20) {
                    char buf[8];
                    std::snprintf(buf, sizeof(buf), "\\u%04x", c);
                    out += buf;
                } else {
                    out += ch;
                }
        }
    }
    out += '"';
}

struct JParser {
    const char* p = nullptr;
    const char* end = nullptr;
    bool err = false;

    void ws() {
        while (p < end && (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r')) ++p;
    }
    bool lit(const char* s) {
        size_t n = std::strlen(s);
        if ((size_t)(end - p) >= n && std::strncmp(p, s, n) == 0) {
            p += n;
            return true;
        }
        return false;
    }
    JValue value() {
        JValue v;
        ws();
        if (p >= end) { err = true; return v; }
        if (*p == '{') {
            v.t = JValue::T::Obj;
            ++p;
            ws();
            if (p < end && *p == '}') { ++p; return v; }
            while (p < end) {
                ws();
                if (p >= end || *p != '"') { err = true; break; }
                std::string key = stringRaw();
                ws();
                if (p >= end || *p != ':') { err = true; break; }
                ++p;
                v.obj.emplace_back(std::move(key), value());
                if (err) break;
                ws();
                if (p < end && *p == ',') { ++p; continue; }
                if (p < end && *p == '}') { ++p; break; }
                err = true;
                break;
            }
            return v;
        }
        if (*p == '[') {
            v.t = JValue::T::Arr;
            ++p;
            ws();
            if (p < end && *p == ']') { ++p; return v; }
            while (p < end) {
                v.arr.push_back(value());
                if (err) break;
                ws();
                if (p < end && *p == ',') { ++p; continue; }
                if (p < end && *p == ']') { ++p; break; }
                err = true;
                break;
            }
            return v;
        }
        if (*p == '"') {
            v.t = JValue::T::Str;
            v.str = stringRaw();
            return v;
        }
        if (lit("true")) { v.t = JValue::T::Bool; v.b = true; return v; }
        if (lit("false")) { v.t = JValue::T::Bool; v.b = false; return v; }
        if (lit("null")) { v.t = JValue::T::Null; return v; }
        // number
        {
            char* endp = nullptr;
            double d = std::strtod(p, &endp);
            if (endp == p) { err = true; return v; }
            v.t = JValue::T::Num;
            v.num = d;
            p = endp;
            return v;
        }
    }
    std::string stringRaw() {
        std::string out;
        if (p >= end || *p != '"') { err = true; return out; }
        ++p;
        while (p < end) {
            char c = *p++;
            if (c == '"') return out;
            if (c == '\\' && p < end) {
                char e = *p++;
                switch (e) {
                    case '"': out += '"'; break;
                    case '\\': out += '\\'; break;
                    case '/': out += '/'; break;
                    case 'n': out += '\n'; break;
                    case 'r': out += '\r'; break;
                    case 't': out += '\t'; break;
                    case 'b': out += '\b'; break;
                    case 'f': out += '\f'; break;
                    case 'u': {
                        if (end - p >= 4) {
                            char hex[5] = {p[0], p[1], p[2], p[3], 0};
                            unsigned cp = (unsigned)std::strtoul(hex, nullptr, 16);
                            p += 4;
                            // encode UTF-8 (BMP only; surrogate pairs passed through as-is)
                            if (cp < 0x80) {
                                out += (char)cp;
                            } else if (cp < 0x800) {
                                out += (char)(0xC0 | (cp >> 6));
                                out += (char)(0x80 | (cp & 0x3F));
                            } else {
                                out += (char)(0xE0 | (cp >> 12));
                                out += (char)(0x80 | ((cp >> 6) & 0x3F));
                                out += (char)(0x80 | (cp & 0x3F));
                            }
                        }
                        break;
                    }
                    default: out += e; break;
                }
            } else {
                out += c;
            }
        }
        err = true;
        return out;
    }
};

std::string Num(double v) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.6f", v);
    std::string s = buf;
    while (!s.empty() && s.back() == '0') s.pop_back();
    if (!s.empty() && s.back() == '.') s.pop_back();
    if (s.empty() || s == "-") s = "0";
    return s;
}

}  // namespace

// --------------------------------------------------------------------------
// Save / Load
// --------------------------------------------------------------------------

bool SaveProject(const Project& p, const std::string& path, std::string& err) {
    std::string o;
    o += "{\n\"format\": 1,\n\"name\": ";
    EscapeTo(o, p.name);
    o += ",\n\"fps\": " + Num(p.fps) + ",\n\"tracks\": [";
    for (size_t ti = 0; ti < p.tracks.size(); ++ti) {
        const Track& t = p.tracks[ti];
        o += "\n{\"id\": " + std::to_string(t.id);
        o += ", \"type\": " + std::to_string((int)t.type);
        o += ", \"name\": "; EscapeTo(o, t.name);
        o += ", \"locked\": "; o += t.locked ? "true" : "false";
        o += ", \"hidden\": "; o += t.hidden ? "true" : "false";
        o += ", \"muted\": "; o += t.muted ? "true" : "false";
        o += ", \"clips\": [";
        for (size_t ci = 0; ci < t.clips.size(); ++ci) {
            const Clip& c = t.clips[ci];
            o += "\n{\"id\": " + std::to_string(c.id);
            o += ", \"media\": "; EscapeTo(o, c.mediaPath);
            o += ", \"start\": " + Num(c.start);
            o += ", \"duration\": " + Num(c.duration);
            o += ", \"in\": " + Num(c.inPoint);
            o += ", \"volume\": " + Num(c.volume);
            o += ", \"opacity\": " + Num(c.opacity);
            // Text clip fields
            if (c.isText) {
                o += ", \"isText\": true";
                o += ", \"text\": "; EscapeTo(o, c.text);
                o += ", \"fontSize\": " + Num(c.fontSize);
                o += ", \"textColor\": " + std::to_string(c.textColor);
                o += ", \"bgColor\": " + std::to_string(c.bgColor);
                o += ", \"textPos\": " + std::to_string(c.textPos);
            }
            // Transition fields
            o += ", \"transitionIn\": " + Num(c.transitionIn);
            o += ", \"transitionOut\": " + Num(c.transitionOut);
            o += "}";
            if (ci + 1 < t.clips.size()) o += ",";
        }
        o += "]}";
        if (ti + 1 < p.tracks.size()) o += ",";
    }
    o += "\n],\n\"nextClipId\": " + std::to_string(p.nextClipId);
    o += ",\n\"nextTrackId\": " + std::to_string(p.nextTrackId);
    o += "\n}\n";

    FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) {
        err = "Cannot write file: " + path;
        return false;
    }
    size_t n = std::fwrite(o.data(), 1, o.size(), f);
    std::fclose(f);
    if (n != o.size()) {
        err = "Write failed (disk full?)";
        return false;
    }
    return true;
}

bool LoadProject(Project& p, std::vector<std::shared_ptr<MediaFile>>& mediaPool,
                 const std::string& path, std::string& err) {
    FILE* f = std::fopen(path.c_str(), "rb");
    if (!f) {
        err = "Cannot open file: " + path;
        return false;
    }
    std::string data;
    {
        char buf[65536];
        size_t n;
        while ((n = std::fread(buf, 1, sizeof(buf), f)) > 0) data.append(buf, n);
    }
    std::fclose(f);

    JParser jp;
    jp.p = data.c_str();
    jp.end = data.c_str() + data.size();
    JValue root = jp.value();
    jp.ws();
    if (jp.err || root.t != JValue::T::Obj) {
        err = "File is not valid JSON";
        return false;
    }

    Project np;
    if (const JValue* v = root.find("name"))
        if (v->t == JValue::T::Str) np.name = v->str;
    if (const JValue* v = root.find("fps"))
        if (v->t == JValue::T::Num && v->num >= 1.0 && v->num <= 240.0) np.fps = v->num;

    struct MediaRef {
        std::string path;
        std::shared_ptr<MediaFile> file;
    };
    std::vector<MediaRef> refs;

    if (const JValue* tracks = root.find("tracks")) {
        if (tracks->t == JValue::T::Arr) {
            for (const JValue& tv : tracks->arr) {
                if (tv.t != JValue::T::Obj) continue;
                Track t;
                t.type = TrackType::Video;
                if (const JValue* v = tv.find("type"))
                    if (v->t == JValue::T::Num) t.type = v->num == 1.0 ? TrackType::Audio : TrackType::Video;
                if (const JValue* v = tv.find("name"))
                    if (v->t == JValue::T::Str) t.name = v->str;
                if (const JValue* v = tv.find("locked"))
                    if (v->t == JValue::T::Bool) t.locked = v->b;
                if (const JValue* v = tv.find("hidden"))
                    if (v->t == JValue::T::Bool) t.hidden = v->b;
                if (const JValue* v = tv.find("muted"))
                    if (v->t == JValue::T::Bool) t.muted = v->b;

                if (t.name.empty()) t.name = t.type == TrackType::Video ? "V" : "A";

                if (const JValue* clips = tv.find("clips")) {
                    if (clips->t == JValue::T::Arr) {
                        for (const JValue& cv : clips->arr) {
                            if (cv.t != JValue::T::Obj) continue;
                            Clip c;
                            if (const JValue* v = cv.find("media"))
                                if (v->t == JValue::T::Str) c.mediaPath = v->str;
                            if (const JValue* v = cv.find("start"))
                                if (v->t == JValue::T::Num) c.start = std::max(0.0, v->num);
                            if (const JValue* v = cv.find("duration"))
                                if (v->t == JValue::T::Num) c.duration = std::max(0.02, v->num);
                            if (const JValue* v = cv.find("in"))
                                if (v->t == JValue::T::Num) c.inPoint = std::max(0.0, v->num);
                            if (const JValue* v = cv.find("volume"))
                                if (v->t == JValue::T::Num) c.volume = std::min(2.0, std::max(0.0, v->num));
                            if (const JValue* v = cv.find("opacity"))
                                if (v->t == JValue::T::Num) c.opacity = std::min(1.0, std::max(0.0, v->num));
                            // Text clip fields
                            if (const JValue* v = cv.find("isText"))
                                if (v->t == JValue::T::Bool) c.isText = v->b;
                            if (const JValue* v = cv.find("text"))
                                if (v->t == JValue::T::Str) c.text = v->str;
                            if (const JValue* v = cv.find("fontSize"))
                                if (v->t == JValue::T::Num) c.fontSize = (float)std::min(512.0, std::max(8.0, v->num));
                            if (const JValue* v = cv.find("textColor"))
                                if (v->t == JValue::T::Num) c.textColor = (unsigned int)v->num;
                            if (const JValue* v = cv.find("bgColor"))
                                if (v->t == JValue::T::Num) c.bgColor = (unsigned int)v->num;
                            if (const JValue* v = cv.find("textPos"))
                                if (v->t == JValue::T::Num) c.textPos = (int)v->num;
                            // Transition fields
                            if (const JValue* v = cv.find("transitionIn"))
                                if (v->t == JValue::T::Num) c.transitionIn = std::min(10.0, std::max(0.0, v->num));
                            if (const JValue* v = cv.find("transitionOut"))
                                if (v->t == JValue::T::Num) c.transitionOut = std::min(10.0, std::max(0.0, v->num));
                            // Text clips don't need a media path
                            if (!c.isText && c.mediaPath.empty()) continue;
                            if (c.isText && c.text.empty() && c.mediaPath.empty()) c.text = "Text";
                            // Only add media references for non-text clips with a path
                            if (!c.isText && !c.mediaPath.empty())
                                refs.push_back({c.mediaPath, nullptr});
                            t.clips.push_back(std::move(c));
                        }
                    }
                }
                np.tracks.push_back(std::move(t));
            }
        }
    }

    // Re-probe referenced media, reuse already-imported pool entries when possible.
    for (auto& r : refs) {
        bool found = false;
        for (const auto& m : mediaPool) {
            if (m && m->path == r.path) {
                r.file = m;
                found = true;
                break;
            }
        }
        if (!found) {
            auto m = ProbeMediaFile(r.path);
            if (!m->error.empty()) {
                // keep as placeholder
            }
            mediaPool.push_back(m);
            r.file = m;
        }
    }

    for (Track& t : np.tracks) {
        for (Clip& c : t.clips) {
            for (const auto& r : refs) {
                if (r.path == c.mediaPath) {
                    c.media = r.file;
                    c.missing = !r.file || !r.file->error.empty();
                    break;
                }
            }
        }
    }

    if (const JValue* v = root.find("nextClipId"))
        if (v->t == JValue::T::Num) np.nextClipId = (int)v->num;
    if (const JValue* v = root.find("nextTrackId"))
        if (v->t == JValue::T::Num) np.nextTrackId = (int)v->num;
    np.sortClips();
    np.ensureDefaultTracks();

    p = std::move(np);
    return true;
}
