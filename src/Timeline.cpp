// Timeline.cpp - multi-track timeline: ruler, track headers, clip editing
#include <algorithm>
#include <cmath>
#include <cstdio>

#include "App.h"
#include "imgui.h"

namespace {

constexpr float kHeadW = 178.0f;
constexpr float kRulerH = 30.0f;
constexpr float kTrackH = 66.0f;
constexpr float kCornerW = kHeadW;
constexpr double kMinDur = 0.05;

ImU32 WithAlpha(ImU32 c, float a) {
    ImVec4 v = ImGui::ColorConvertU32ToFloat4(c);
    v.w *= a;
    return ImGui::ColorConvertFloat4ToU32(v);
}

ImU32 ScaleColor(ImU32 c, float s) {
    ImVec4 v = ImGui::ColorConvertU32ToFloat4(c);
    v.x *= s; v.y *= s; v.z *= s;
    return ImGui::ColorConvertFloat4ToU32(v);
}

ImU32 ClipBaseColor(const Clip& c) {
    if (c.missing) return IM_COL32(120, 40, 40, 255);
    if (c.isText) return IM_COL32(234, 179, 8, 255);  // amber/gold for text clips
    if (!c.media) return IM_COL32(70, 70, 70, 255);
    switch (c.media->kind) {
        case MediaKind::Video: return IM_COL32(37, 99, 235, 255);
        case MediaKind::Image: return IM_COL32(124, 58, 237, 255);
        case MediaKind::Audio: return IM_COL32(22, 163, 74, 255);
    }
    return IM_COL32(70, 70, 70, 255);
}

enum class DragMode { None = 0, Move, TrimIn, TrimOut };
struct DragState {
    int clipId = -1;
    DragMode mode = DragMode::None;
    double grabOff = 0.0;       // time offset between mouse and clip start
    double origStart = 0, origDur = 0, origIn = 0;
    int origTrack = -1;
    bool horizontalOnly = false;
};
DragState g_drag;

double SnapTime(App& a, double t, double dur, bool useEnd, int ignoreClipId) {
    if (!a.snap || ImGui::GetIO().KeyAlt) return t;
    const double tol = 10.0 / a.pps;
    double best = t;
    double bestD = tol;
    auto consider = [&](double p) {
        double d = std::fabs(t - p);
        if (d < bestD) { bestD = d; best = p; }
    };
    consider(0.0);
    consider(a.playhead);
    consider(a.projectDuration());
    for (const Track& tr : a.project.tracks) {
        for (const Clip& c : tr.clips) {
            if (c.id == ignoreClipId) continue;
            consider(c.start);
            consider(c.start + c.duration);
        }
    }
    (void)dur;
    (void)useEnd;
    return best;
}

void MoveClipToTrack(App& a, int clipId, int targetIdx) {
    Project& p = a.project;
    int curIdx = -1;
    size_t curPos = 0;
    Clip clip;
    bool found = false;
    for (size_t i = 0; i < p.tracks.size(); ++i) {
        for (size_t j = 0; j < p.tracks[i].clips.size(); ++j) {
            if (p.tracks[i].clips[j].id == clipId) {
                curIdx = (int)i;
                curPos = j;
                clip = p.tracks[i].clips[j];
                found = true;
                break;
            }
        }
        if (found) break;
    }
    if (!found || curIdx == targetIdx) return;
    if (targetIdx < 0 || targetIdx >= (int)p.tracks.size()) return;
    // Text clips can move to any unlocked video track; other clips use acceptsMedia
    bool canMove = false;
    if (clip.isText) {
        canMove = p.tracks[targetIdx].type == TrackType::Video && !p.tracks[targetIdx].locked;
    } else {
        canMove = p.tracks[targetIdx].acceptsMedia(clip.media);
    }
    if (!canMove) return;

    p.tracks[curIdx].clips.erase(p.tracks[curIdx].clips.begin() + curPos);
    p.tracks[targetIdx].clips.push_back(clip);
    p.sortClips();
}

bool ToggleButton(const char* label, bool active, const char* tooltip) {
    if (active) {
        ImGui::PushStyleColor(ImGuiCol_Button, IM_COL32(59, 130, 246, 255));
        ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(255, 255, 255, 255));
    } else {
        ImGui::PushStyleColor(ImGuiCol_Button, IM_COL32(35, 41, 53, 255));
        ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(148, 163, 184, 255));
    }
    bool clicked = ImGui::SmallButton(label);
    if (ImGui::IsItemHovered() && tooltip) ImGui::SetTooltip("%s", tooltip);
    ImGui::PopStyleColor(2);
    return clicked;
}

void DrawRuler(App& a, ImVec2 p0, float w) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(p0, ImVec2(p0.x + w, p0.y + kRulerH), IM_COL32(16, 19, 26, 255));
    double dur = std::max(a.projectDuration(), 30.0);
    static const double steps[] = {0.1, 0.25, 0.5, 1.0, 2.0, 5.0, 10.0, 15.0, 30.0,
                                   60.0, 120.0, 300.0, 600.0, 1800.0, 3600.0};
    double step = steps[sizeof(steps) / sizeof(steps[0]) - 1];
    for (double s : steps) {
        if (s * a.pps >= 64.0) { step = s; break; }
    }
    double t = std::floor(a.scrollX / a.pps / step) * step;
    for (; t <= dur + 60.0; t += step) {
        float x = p0.x + (float)(t * a.pps) - a.scrollX;
        if (x < p0.x - 200) continue;
        if (x > p0.x + w) break;
        dl->AddLine(ImVec2(x, p0.y + kRulerH - 10), ImVec2(x, p0.y + kRulerH),
                    IM_COL32(120, 132, 155, 200));
        char buf[64];
        std::snprintf(buf, sizeof(buf), "%s", TimecodeString(t, a.project.fps).c_str());
        dl->AddText(ImVec2(x + 4, p0.y + 4), IM_COL32(148, 163, 184, 255), buf);
        for (int m = 1; m < 5; ++m) {
            float mx = x + (float)(step / 5.0 * m * a.pps);
            if (mx > p0.x + w) break;
            dl->AddLine(ImVec2(mx, p0.y + kRulerH - 5), ImVec2(mx, p0.y + kRulerH),
                        IM_COL32(90, 100, 120, 140));
        }
    }

    // Playhead marker in the ruler.
    float px = p0.x + (float)(a.playhead * a.pps) - a.scrollX;
    if (px >= p0.x - 2 && px <= p0.x + w + 2) {
        dl->AddRectFilled(ImVec2(px - 1, p0.y + 3), ImVec2(px + 1, p0.y + kRulerH),
                          IM_COL32(96, 165, 250, 255));
        dl->AddTriangleFilled(ImVec2(px - 6, p0.y), ImVec2(px + 6, p0.y),
                              ImVec2(px, p0.y + 9), IM_COL32(96, 165, 250, 255));
    }
}

}  // namespace

std::string TimecodeString(double seconds, double fps) {
    if (seconds < 0) seconds = 0;
    if (fps < 1.0) fps = 30.0;
    int64_t total = (int64_t)std::llround(seconds * fps);
    int64_t f = total % (int64_t)fps;
    int64_t s = (total / (int64_t)fps) % 60;
    int64_t m = (total / ((int64_t)fps * 60)) % 60;
    int64_t h = total / ((int64_t)fps * 3600);
    char buf[64];
    if (h > 0)
        std::snprintf(buf, sizeof(buf), "%02d:%02d:%02d:%02d", (int)h, (int)m, (int)s, (int)f);
    else
        std::snprintf(buf, sizeof(buf), "%02d:%02d:%02d", (int)m, (int)s, (int)f);
    return buf;
}

void RenderTimeline(App& a) {
    Project& p = a.project;
    p.ensureDefaultTracks();

    ImVec2 avail = ImGui::GetContentRegionAvail();
    if (avail.y < 160) avail.y = 160;

    // ---------------- toolbar ----------------
    {
        // Tool selection buttons (Select / Razor / Trim / Text)
        auto ToolBtn = [&a](const char* label, Tool tool, const char* tooltip, const char* shortcut) {
            bool active = (a.activeTool == tool);
            if (active) {
                ImGui::PushStyleColor(ImGuiCol_Button, IM_COL32(59, 130, 246, 255));
                ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(255, 255, 255, 255));
            }
            if (ImGui::SmallButton(label)) a.activeTool = tool;
            if (active) ImGui::PopStyleColor(2);
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s (%s)", tooltip, shortcut);
            ImGui::SameLine();
        };
        ToolBtn(" Select ", Tool::Select, "Move and select clips", "V");
        ToolBtn(" Razor ", Tool::Razor, "Click on a clip to split it", "B");
        ToolBtn(" Trim ", Tool::Trim, "Trim clip edges", "T");
        ToolBtn(" Text ", Tool::Text, "Click on a video track to add text", "Y");

        ImGui::Dummy(ImVec2(4, 1));
        ImGui::SameLine();
        if (ImGui::Button("+ Video")) {
            a.pushUndo();
            p.addTrack(TrackType::Video);
        }
        ImGui::SameLine();
        if (ImGui::Button("+ Audio")) {
            a.pushUndo();
            p.addTrack(TrackType::Audio);
        }
        ImGui::SameLine();
        ImGui::Dummy(ImVec2(8, 1));
        ImGui::SameLine();
        if (ToggleButton("Snap", a.snap, "Snap clips to edges and playhead (Alt to bypass)")) a.snap = !a.snap;
        ImGui::SameLine();
        ImGui::Dummy(ImVec2(8, 1));
        ImGui::SameLine();
        if (ImGui::SmallButton(" - ")) a.pps = std::max(4.0, a.pps / 1.3);
        ImGui::SameLine();
        if (ImGui::SmallButton(" + ")) a.pps = std::min(4000.0, a.pps * 1.3);
        ImGui::SameLine();
        if (ImGui::SmallButton("Fit")) {
            double d = p.duration() + 2.0;
            if (d > 0.5) a.pps = std::min(4000.0, std::max(4.0, (avail.x - kHeadW - 24) / d));
            a.scrollX = 0;
        }

        // right side: timecode + zoom level
        float rightW = 260;
        float tx = ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x - rightW;
        ImGui::SameLine();
        ImGui::SetCursorPosX(tx);
        ImGui::Text("%s  /  %s", TimecodeString(a.playhead, p.fps).c_str(),
                    TimecodeString(p.duration(), p.fps).c_str());
        ImGui::SameLine();
        ImGui::TextDisabled("zoom %.0fx", (int)(a.pps / 60.0 * 100) / 100.0);
    }

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::Dummy(ImVec2(1, 2));

    ImVec2 bodySize = ImGui::GetContentRegionAvail();
    bodySize.y -= 6;
    if (bodySize.y < 120) bodySize.y = 120;

    float laneW = bodySize.x - kCornerW;
    if (laneW < 100) laneW = 100;

    // ---------------- corner + ruler ----------------
    ImGui::BeginChild("corner", ImVec2(kCornerW, kRulerH), ImGuiChildFlags_Borders,
                      ImGuiWindowFlags_NoScrollbar);
    {
        ImVec2 q0 = ImGui::GetCursorScreenPos();
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->AddRectFilled(q0, ImVec2(q0.x + kCornerW, q0.y + kRulerH), IM_COL32(16, 19, 26, 255));
        dl->AddText(ImVec2(q0.x + 10, q0.y + 8), IM_COL32(148, 163, 184, 255), "TRACKS");
    }
    ImGui::EndChild();

    ImGui::SameLine(0, 0);
    ImGui::BeginChild("ruler", ImVec2(laneW, kRulerH), ImGuiChildFlags_Borders,
                      ImGuiWindowFlags_NoScrollbar);
    {
        ImVec2 r0 = ImGui::GetCursorScreenPos();
        DrawRuler(a, r0, laneW);
        // scrub interaction
        ImGui::SetCursorScreenPos(r0);
        ImGui::InvisibleButton("rulerhit", ImVec2(laneW, kRulerH), ImGuiButtonFlags_MouseButtonLeft);
        if (ImGui::IsItemActive()) {
            double t = (ImGui::GetIO().MousePos.x - r0.x + a.scrollX) / a.pps;
            a.playhead = std::max(0.0, t);
            if (a.playing) a.audio.play(a.playhead);
            a.dirtyAudio = true;
        }
        a.scrollX = std::max(0.0f, a.scrollX);
    }
    ImGui::EndChild();

    // ---------------- headers + lanes ----------------
    float bodyH = bodySize.y - kRulerH;

    ImGui::BeginChild("heads", ImVec2(kCornerW, bodyH), ImGuiChildFlags_Borders,
                      ImGuiWindowFlags_NoScrollbar);
    {
        ImVec2 h0 = ImGui::GetCursorScreenPos();
        ImDrawList* dl = ImGui::GetWindowDrawList();
        int removedTrack = -1;
        for (size_t i = 0; i < p.tracks.size(); ++i) {
            Track& t = p.tracks[i];
            float y = h0.y + i * kTrackH - a.scrollY;
            if (y + kTrackH < h0.y || y > h0.y + bodyH) continue;

            // select track by clicking its header
            ImGui::SetCursorScreenPos(ImVec2(h0.x + 4, y + 4));
            char idbuf[64];
            std::snprintf(idbuf, sizeof(idbuf), "head%d", t.id);
            ImGui::InvisibleButton(idbuf, ImVec2(kCornerW - 8, kTrackH - 8),
                                   ImGuiButtonFlags_MouseButtonLeft);
            if (ImGui::IsItemActivated()) a.selTrackId = t.id;

            bool isVideo = t.type == TrackType::Video;
            ImU32 bg = isVideo ? IM_COL32(37, 99, 235, 36) : IM_COL32(22, 163, 74, 36);
            dl->AddRectFilled(ImVec2(h0.x + 4, y + 4), ImVec2(h0.x + kCornerW - 4, y + kTrackH - 4),
                              bg, 5.0f);
            if (a.selTrackId == t.id)
                dl->AddRect(ImVec2(h0.x + 4, y + 4), ImVec2(h0.x + kCornerW - 4, y + kTrackH - 4),
                            IM_COL32(96, 165, 250, 220), 5.0f, 0, 1.5f);
            else
                dl->AddRect(ImVec2(h0.x + 4, y + 4), ImVec2(h0.x + kCornerW - 4, y + kTrackH - 4),
                            IM_COL32(48, 55, 70, 190), 5.0f);

            dl->AddText(ImVec2(h0.x + 12, y + 10), IM_COL32(226, 232, 240, 255), t.name.c_str());
            std::snprintf(idbuf, sizeof(idbuf), "%s - %s", t.name.c_str(),
                          isVideo ? "video/image" : "audio");
            dl->AddText(ImVec2(h0.x + 12, y + 26), IM_COL32(148, 163, 184, 255), idbuf);

            // toggles
            ImGui::SetCursorScreenPos(ImVec2(h0.x + 10, y + kTrackH - 26));
            ImGui::BeginGroup();
            {
                char b1[64], b2[64], b3[64];
                std::snprintf(b1, sizeof(b1), "L%d", t.id);
                std::snprintf(b2, sizeof(b2), "V%d", t.id);
                std::snprintf(b3, sizeof(b3), "M%d", t.id);
                if (ToggleButton(b1, t.locked, "Lock track (protect from edits)")) {
                    a.pushUndo();
                    t.locked = !t.locked;
                }
                ImGui::SameLine();
                if (isVideo) {
                    if (ToggleButton(b2, !t.hidden, "Toggle track video output (eye)")) {
                        a.pushUndo();
                        t.hidden = !t.hidden;
                    }
                    ImGui::SameLine();
                }
                if (ToggleButton(b3, !t.muted, "Mute / unmute track audio")) {
                    a.pushUndo();
                    t.muted = !t.muted;
                }
                ImGui::SameLine();
                ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(220, 80, 80, 200));
                std::snprintf(b1, sizeof(b1), "x%d", t.id);
                if (ImGui::SmallButton(b1)) removedTrack = (int)i;
                ImGui::PopStyleColor();
            }
            ImGui::EndGroup();
        }
        if (removedTrack >= 0 && p.tracks.size() > 1) {
            a.pushUndo();
            p.tracks.erase(p.tracks.begin() + removedTrack);
            if (a.selTrackId >= 0 && p.trackIndexById(a.selTrackId) < 0) a.selTrackId = -1;
        }
    }
    ImGui::EndChild();

    ImGui::SameLine(0, 0);
    ImGui::BeginChild("lanes", ImVec2(laneW, bodyH), ImGuiChildFlags_Borders,
                      ImGuiWindowFlags_NoScrollbar);
    {
        ImVec2 p0 = ImGui::GetCursorScreenPos();
        ImDrawList* dl = ImGui::GetWindowDrawList();
        float totalTracksH = (float)p.tracks.size() * kTrackH + 8;
        float contentW = (float)(std::max(p.duration() + 30.0, 30.0) * a.pps);
        float maxScrollX = std::max(0.0f, contentW - laneW);
        float maxScrollY = std::max(0.0f, totalTracksH - bodyH);

        // wheel: zoom (ctrl) or horizontal scroll; shift+wheel vertical
        if (ImGui::IsWindowHovered()) {
            ImGuiIO& io = ImGui::GetIO();
            if (io.MouseWheel != 0.0f || io.MouseWheelH != 0.0f) {
                if (io.KeyCtrl && io.MouseWheel != 0.0f) {
                    double t = (io.MousePos.x - p0.x + a.scrollX) / a.pps;
                    a.pps = std::min(4000.0, std::max(4.0, a.pps * (1.0 + 0.12 * io.MouseWheel)));
                    a.scrollX = (float)(t * a.pps) - (io.MousePos.x - p0.x);
                } else {
                    if (io.KeyShift && io.MouseWheel != 0.0f)
                        a.scrollY -= io.MouseWheel * 60.0f;
                    else if (io.MouseWheelH != 0.0f)
                        a.scrollX -= io.MouseWheelH * 60.0f;
                    else
                        a.scrollX -= io.MouseWheel * 60.0f;
                }
            }
        }
        a.scrollX = std::min(a.scrollX, maxScrollX);
        a.scrollX = std::max(0.0f, a.scrollX);
        a.scrollY = std::min(a.scrollY, maxScrollY);
        a.scrollY = std::max(0.0f, a.scrollY);

        // background
        dl->AddRectFilled(p0, ImVec2(p0.x + laneW, p0.y + bodyH), IM_COL32(13, 15, 21, 255));

        // grid lines + row stripes
        for (size_t i = 0; i <= p.tracks.size(); ++i) {
            float y = p0.y + (float)i * kTrackH - a.scrollY;
            if (y < p0.y - 2 || y > p0.y + bodyH + 2) continue;
            dl->AddLine(ImVec2(p0.x, y), ImVec2(p0.x + laneW, y), IM_COL32(40, 46, 60, 120));
        }
        {
            double step = 1.0;
            static const double steps[] = {0.5, 1.0, 2.0, 5.0, 10.0, 30.0, 60.0, 300.0, 600.0};
            for (double s : steps)
                if (s * a.pps >= 64.0) { step = s; break; }
            for (double t = std::floor(a.scrollX / a.pps / step) * step;; t += step) {
                float x = p0.x + (float)(t * a.pps) - a.scrollX;
                if (x > p0.x + laneW) break;
                if (x >= p0.x)
                    dl->AddLine(ImVec2(x, p0.y), ImVec2(x, p0.y + bodyH), IM_COL32(40, 46, 60, 90));
                if (t > 1e7) break;
            }
        }

        // base click-catcher: click empty space = deselect + move playhead
        // (or create text clip when Text tool is active)
        ImGui::SetCursorScreenPos(p0);
        ImGui::InvisibleButton("lanebg", ImVec2(laneW, bodyH), ImGuiButtonFlags_MouseButtonLeft);
        if (ImGui::IsItemActivated()) {
            double t = (ImGui::GetIO().MousePos.x - p0.x + a.scrollX) / a.pps;
            if (a.activeTool == Tool::Text) {
                // Text tool: create a text clip on the clicked video track
                int targetTrack = (int)std::floor((ImGui::GetIO().MousePos.y - p0.y + a.scrollY) / kTrackH);
                if (targetTrack >= 0 && targetTrack < (int)p.tracks.size() &&
                    p.tracks[targetTrack].type == TrackType::Video && !p.tracks[targetTrack].locked) {
                    a.addTextClip(t, targetTrack);
                } else {
                    a.notifyStatus("Text clips require an unlocked video track");
                }
            } else {
                a.selClipId = -1;
                a.playhead = std::max(0.0, t);
                if (a.playing) a.audio.play(a.playhead);
            }
        }

        // ---- active drag handling (before widgets, applies to grabbed clip) ----
        if (g_drag.clipId >= 0 && ImGui::IsMouseDown(0)) {
            ImGuiIO& io = ImGui::GetIO();
            double t = (io.MousePos.x - p0.x + a.scrollX) / a.pps;
            int ti = -1;
            Clip* c = p.findClip(g_drag.clipId, &ti);
            Track* home = (ti >= 0) ? &p.tracks[ti] : nullptr;
            if (c && home) {
                double mediaDur = (c->media && c->media->duration > 0) ? c->media->duration : 3600.0;
                bool isImage = c->media && c->media->kind == MediaKind::Image;
                // Text clips behave like images for trimming (no inPoint adjustment)
                bool treatAsImage = isImage || c->isText;
                if (g_drag.mode == DragMode::Move) {
                    double ns = std::max(0.0, t - g_drag.grabOff);
                    ns = SnapTime(a, ns, c->duration, false, c->id);
                    c->start = ns;
                    int target = (int)std::floor((io.MousePos.y - p0.y + a.scrollY) / kTrackH);
                    if (target >= 0 && target < (int)p.tracks.size() && target != ti) {
                        // Text clips can move to any unlocked video track
                        bool canMove = false;
                        if (c->isText) {
                            canMove = p.tracks[target].type == TrackType::Video && !p.tracks[target].locked;
                        } else {
                            canMove = p.tracks[target].acceptsMedia(c->media);
                        }
                        if (canMove) {
                            MoveClipToTrack(a, c->id, target);
                        }
                    }
                } else if (g_drag.mode == DragMode::TrimIn) {
                    double ns = SnapTime(a, t, 0, false, c->id);
                    double delta = ns - g_drag.origStart;
                    if (treatAsImage) {
                        c->start = std::max(0.0, ns);
                        c->duration = std::max(kMinDur, g_drag.origDur + (g_drag.origStart - c->start));
                    } else {
                        double newIn = g_drag.origIn + delta;
                        newIn = std::max(0.0, std::min(newIn, mediaDur - kMinDur));
                        c->start = std::max(0.0, g_drag.origStart + (newIn - g_drag.origIn));
                        c->inPoint = newIn;
                        c->duration = std::max(kMinDur, g_drag.origDur - (newIn - g_drag.origIn));
                    }
                } else if (g_drag.mode == DragMode::TrimOut) {
                    double ne = SnapTime(a, t, 0, true, c->id);
                    double maxDur = treatAsImage ? 3600.0 : std::max(kMinDur, mediaDur - c->inPoint);
                    c->duration = std::min(maxDur, std::max(kMinDur, ne - c->start));
                }
                a.dirtyAudio = true;
            }
        }
        if (g_drag.clipId >= 0 && ImGui::IsMouseReleased(0)) {
            p.sortClips();
            a.dirtyAudio = true;
            g_drag.clipId = -1;
            g_drag.mode = DragMode::None;
        }

        // ---- clips ----
        for (size_t i = 0; i < p.tracks.size(); ++i) {
            const Track& tr = p.tracks[i];
            float y = p0.y + (float)i * kTrackH - a.scrollY;
            if (y + kTrackH < p0.y || y > p0.y + bodyH) continue;

            for (const Clip& c : tr.clips) {
                float x = p0.x + (float)(c.start * a.pps) - a.scrollX;
                float w = (float)(c.duration * a.pps);
                if (x + w < p0.x - 4 || x > p0.x + laneW + 4) continue;

                char idbuf[64];
                std::snprintf(idbuf, sizeof(idbuf), "clip%d", c.id);
                ImGui::SetCursorScreenPos(ImVec2(x + 1, y + 3));
                ImGui::InvisibleButton(idbuf, ImVec2(std::max(w - 2, 4.0f), kTrackH - 6),
                                       ImGuiButtonFlags_MouseButtonLeft);
                bool hov = ImGui::IsItemHovered();
                bool act = ImGui::IsItemActivated();
                bool active = ImGui::IsItemActive();
                (void)active;
                if (act) {
                    ImGuiIO& io = ImGui::GetIO();
                    float mx = io.MousePos.x - x;
                    double clickTime = (io.MousePos.x - p0.x + a.scrollX) / a.pps;

                    if (a.activeTool == Tool::Razor) {
                        // Razor: split clip at click position
                        a.selClipId = c.id;
                        a.selTrackId = tr.id;
                        a.splitClipAtTime(c.id, clickTime);
                    } else if (a.activeTool == Tool::Trim) {
                        // Trim: only allow edge trimming, no move
                        a.pushUndo();
                        a.selClipId = c.id;
                        a.selTrackId = tr.id;
                        g_drag.clipId = c.id;
                        g_drag.origStart = c.start;
                        g_drag.origDur = c.duration;
                        g_drag.origIn = c.inPoint;
                        g_drag.origTrack = (int)i;
                        if (mx < 12.0f) g_drag.mode = DragMode::TrimIn;
                        else if (mx > w - 12.0f) g_drag.mode = DragMode::TrimOut;
                        else g_drag.mode = DragMode::None;  // no move in trim mode
                    } else {
                        // Select tool: existing behavior (move + trim)
                        a.pushUndo();
                        a.selClipId = c.id;
                        a.selTrackId = tr.id;
                        g_drag.clipId = c.id;
                        g_drag.origStart = c.start;
                        g_drag.origDur = c.duration;
                        g_drag.origIn = c.inPoint;
                        g_drag.origTrack = (int)i;
                        if (mx < 8.0f) g_drag.mode = DragMode::TrimIn;
                        else if (mx > w - 8.0f) g_drag.mode = DragMode::TrimOut;
                        else {
                            g_drag.mode = DragMode::Move;
                            g_drag.grabOff = (io.MousePos.x - p0.x + a.scrollX) / a.pps - c.start;
                        }
                    }
                }
                if (ImGui::IsItemClicked(1)) {
                    a.selClipId = c.id;
                    a.selTrackId = tr.id;
                    ImGui::OpenPopup("clipmenu");
                }

                // draw
                ImU32 base = ClipBaseColor(c);
                dl->AddRectFilled(ImVec2(x + 1, y + 3), ImVec2(x + w - 1, y + kTrackH - 3),
                                  ScaleColor(base, 0.55f), 5.0f);
                dl->AddRectFilled(ImVec2(x + 1, y + 3), ImVec2(x + w - 1, y + 10),
                                  base, 5.0f, ImDrawFlags_RoundCornersTop);
                if (tr.locked)
                    dl->AddRectFilled(ImVec2(x + 1, y + 3), ImVec2(x + w - 1, y + kTrackH - 3),
                                      IM_COL32(0, 0, 0, 110), 5.0f);

                // audio waveform
                if (c.media && c.media->kind == MediaKind::Audio && !c.media->peaks.empty() &&
                    w > 8) {
                    const std::vector<float>& peaks = c.media->peaks;
                    double pps2 = (double)w / c.duration;  // px per source second
                    double srcDur = c.inPoint + c.duration;
                    size_t pn = peaks.size();
                    float midY = y + (kTrackH + 12) * 0.5f;
                    float amp = (kTrackH - 26) * 0.5f;
                    for (float px = 4; px < w - 4; px += 2.0f) {
                        double st = c.inPoint + (double)(px - 4) / pps2;
                        double en = c.inPoint + (double)(px - 2) / pps2;
                        if (st > srcDur) break;
                        size_t b0 = (size_t)(st / std::max(srcDur, 0.001) * pn);
                        size_t b1 = (size_t)(en / std::max(srcDur, 0.001) * pn);
                        b0 = std::min(b0, pn - 1);
                        b1 = std::min(std::max(b1, b0 + 1), pn);
                        float v = 0;
                        for (size_t b = b0; b < b1; ++b) v = std::max(v, peaks[b]);
                        float hh = std::max(1.0f, v * amp);
                        dl->AddRectFilled(ImVec2(x + px, midY - hh), ImVec2(x + px + 1.4f, midY + hh),
                                          IM_COL32(190, 255, 210, 130));
                    }
                }

                // labels
                std::string labelStr;
                if (c.isText) {
                    labelStr = "T: " + c.text;
                    if (labelStr.size() > 40) labelStr = labelStr.substr(0, 37) + "...";
                } else {
                    labelStr = c.media ? c.media->name : c.mediaPath;
                }
                const char* nm = labelStr.c_str();
                if (w > 34) {
                    ImGui::PushClipRect(ImVec2(x + 2, y), ImVec2(x + w - 2, y + kTrackH), true);
                    dl->AddText(ImVec2(x + 6, y + 14), IM_COL32(240, 245, 252, 235), nm);
                    char sub[64];
                    if (c.transitionIn > 0.0 || c.transitionOut > 0.0)
                        std::snprintf(sub, sizeof(sub), "%.1fs  fade:%.1f/%.1f", c.duration,
                                      c.transitionIn, c.transitionOut);
                    else
                        std::snprintf(sub, sizeof(sub), "%.2fs", c.duration);
                    dl->AddText(ImVec2(x + 6, y + kTrackH - 18), IM_COL32(200, 210, 225, 170), sub);
                    ImGui::PopClipRect();
                }

                // Transition indicators (small triangles at clip edges)
                if (c.transitionIn > 0.0 && w > 8) {
                    float tiW = std::min((float)(c.transitionIn * a.pps), w * 0.3f);
                    dl->AddRectFilled(ImVec2(x + 1, y + 3), ImVec2(x + 1 + tiW, y + kTrackH - 3),
                                      IM_COL32(96, 165, 250, 80), 3.0f, ImDrawFlags_RoundCornersLeft);
                }
                if (c.transitionOut > 0.0 && w > 8) {
                    float toW = std::min((float)(c.transitionOut * a.pps), w * 0.3f);
                    dl->AddRectFilled(ImVec2(x + w - 1 - toW, y + 3), ImVec2(x + w - 1, y + kTrackH - 3),
                                      IM_COL32(96, 165, 250, 80), 3.0f, ImDrawFlags_RoundCornersRight);
                }

                if (a.selClipId == c.id) {
                    dl->AddRect(ImVec2(x + 1, y + 3), ImVec2(x + w - 1, y + kTrackH - 3),
                                IM_COL32(255, 255, 255, 230), 5.0f, 0, 2.0f);
                } else if (hov) {
                    dl->AddRect(ImVec2(x + 1, y + 3), ImVec2(x + w - 1, y + kTrackH - 3),
                                WithAlpha(base, 0.9f), 5.0f, 0, 1.5f);
                }
                // trim affordances
                if (hov && w > 24) {
                    dl->AddRectFilled(ImVec2(x + 1, y + 3), ImVec2(x + 5, y + kTrackH - 3),
                                      IM_COL32(255, 255, 255, hov ? 60 : 0), 3.0f);
                    dl->AddRectFilled(ImVec2(x + w - 5, y + 3), ImVec2(x + w - 1, y + kTrackH - 3),
                                      IM_COL32(255, 255, 255, hov ? 60 : 0), 3.0f);
                }
            }
        }

        // clip context menu
        if (ImGui::BeginPopup("clipmenu")) {
            if (ImGui::MenuItem("Split at Playhead", "S")) a.splitClipAtPlayhead(a.selClipId);
            if (ImGui::MenuItem("Duplicate", "Ctrl+D")) a.duplicateClip(a.selClipId);
            if (ImGui::MenuItem("Delete", "Del")) a.deleteClip(a.selClipId);
            ImGui::Separator();
            if (ImGui::MenuItem("Add Cross Dissolve", nullptr)) {
                a.pushUndo();
                Clip* cc = p.findClip(a.selClipId);
                if (cc) { cc->transitionIn = 0.5; cc->transitionOut = 0.5; }
            }
            ImGui::EndPopup();
        }

        // project end marker
        {
            float ex = p0.x + (float)(p.duration() * a.pps) - a.scrollX;
            if (ex >= p0.x && ex <= p0.x + laneW)
                dl->AddLine(ImVec2(ex, p0.y), ImVec2(ex, p0.y + bodyH), IM_COL32(220, 220, 230, 60),
                            1.0f);
        }

        // playhead across lanes
        {
            float px = p0.x + (float)(a.playhead * a.pps) - a.scrollX;
            if (px >= p0.x - 2 && px <= p0.x + laneW + 2)
                dl->AddLine(ImVec2(px, p0.y), ImVec2(px, p0.y + bodyH), IM_COL32(96, 165, 250, 255),
                            2.0f);
        }
    }
    ImGui::EndChild();
    ImGui::PopStyleVar(1);
}
