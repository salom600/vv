// Panels.cpp - media pool, properties inspector, preview player, file browser
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <set>
#include <string>
#include <vector>

#include "App.h"
#include "imgui.h"

namespace fs = std::filesystem;

// ---------------------------------------------------------------------------
// Media pool
// ---------------------------------------------------------------------------

void RenderMediaPanel(App& a) {
    ImGui::TextUnformatted("MEDIA POOL");
    ImGui::Separator();
    if (ImGui::Button("Import Media...", ImVec2(-1, 0))) {
        a.browserOpen = true;
        a.browserSaveMode = false;
        a.browserImportMode = true;
    }
    ImGui::Spacing();

    if (a.media.empty()) {
        ImGui::TextDisabled("No media yet.");
        ImGui::Spacing();
        ImGui::TextDisabled("Click 'Import Media...' or simply");
        ImGui::TextDisabled("drag & drop files onto the window.");
        ImGui::Spacing();
    }

    int removeIdx = -1;
    for (size_t i = 0; i < a.media.size(); ++i) {
        const auto& m = a.media[i];
        if (!m) continue;

        ImGui::PushID((int)i);

        char info[256];
        if (m->error.empty()) {
            if (m->kind == MediaKind::Audio)
                std::snprintf(info, sizeof(info), "Audio - %s",
                              TimecodeString(m->duration, 30).c_str());
            else if (m->kind == MediaKind::Image)
                std::snprintf(info, sizeof(info), "Image - %dx%d", m->width, m->height);
            else
                std::snprintf(info, sizeof(info), "Video - %dx%d - %s", m->width, m->height,
                              TimecodeString(m->duration, 30).c_str());
        } else {
            std::snprintf(info, sizeof(info), "! %s", m->error.c_str());
        }

        ImGui::BeginGroup();
        {
            char label[512];
            std::snprintf(label, sizeof(label), "%s", m->name.c_str());
            if (ImGui::Selectable(label, false,
                                  ImGuiSelectableFlags_AllowDoubleClick |
                                      ImGuiSelectableFlags_SpanAllColumns,
                                  ImVec2(0, 20))) {
                if (ImGui::IsMouseDoubleClicked(0)) a.insertMediaAtPlayhead(m);
            }
            if (m->error.empty())
                ImGui::TextDisabled("     %s", info);
            else
                ImGui::TextColored(ImVec4(0.95f, 0.4f, 0.4f, 1.0f), "     %s", info);

            ImGui::Indent(6.0f);
            if (ImGui::SmallButton("Add to timeline")) a.insertMediaAtPlayhead(m);
            ImGui::SameLine();
            ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(220, 90, 90, 200));
            if (ImGui::SmallButton("Remove")) removeIdx = (int)i;
            ImGui::PopStyleColor();
            ImGui::Unindent(6.0f);
        }
        ImGui::EndGroup();
        ImGui::PopID();
    }

    if (removeIdx >= 0) {
        // clips keep their shared_ptr, so removal never crashes playback
        a.media.erase(a.media.begin() + removeIdx);
        a.dirtyAudio = true;
        a.notifyStatus("Removed from media pool");
    }
}

// ---------------------------------------------------------------------------
// Properties inspector
// ---------------------------------------------------------------------------

void RenderProperties(App& a) {
    ImGui::TextUnformatted("PROPERTIES");
    ImGui::Separator();

    int ti = -1;
    Clip* c = a.selectedClip(&ti);
    Track* tr = nullptr;
    if (a.selTrackId >= 0) {
        int idx = a.project.trackIndexById(a.selTrackId);
        if (idx >= 0) tr = &a.project.tracks[idx];
    }

    if (!c) {
        ImGui::TextDisabled("Select a clip on the timeline");
        ImGui::TextDisabled("or click a track header to see");
        ImGui::TextDisabled("its properties here.");
        if (tr) {
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Text("Track: %s", tr->name.c_str());
            ImGui::Text("Type: %s", tr->type == TrackType::Video ? "Video / Image" : "Audio");
            ImGui::Text("Clips: %d", (int)tr->clips.size());
        }
        return;
    }

    ImGui::Text("Clip #%d", c->id);
    if (c->media) {
        ImGui::TextDisabled("%s - %s", MediaKindName(c->media->kind), c->media->name.c_str());
        if (c->media->isVideoOrImage() && c->media->width > 0)
            ImGui::TextDisabled("%dx%d", c->media->width, c->media->height);
    } else {
        ImGui::TextColored(ImVec4(0.95f, 0.4f, 0.4f, 1.0f), "Missing media: %s",
                           c->mediaPath.c_str());
    }
    ImGui::Separator();

    auto BeginEdit = [&a]() {
        if (ImGui::IsItemActivated()) a.pushUndo();
    };
    auto EndEdit = [&a]() {
        if (ImGui::IsItemDeactivatedAfterEdit()) {
            a.project.sortClips();
            a.dirtyAudio = true;
        }
    };

    double frame = 1.0 / std::max(a.project.fps, 1.0);

    ImGui::Text("Start (timeline)");
    ImGui::SetNextItemWidth(-1);
    ImGui::InputDouble("##start", &c->start, frame, frame * 10, "%.3f s");
    BeginEdit();
    EndEdit();
    if (ImGui::IsItemDeactivatedAfterEdit()) c->start = std::max(0.0, c->start);

    ImGui::Text("Duration");
    ImGui::SetNextItemWidth(-1);
    ImGui::InputDouble("##dur", &c->duration, frame, frame * 10, "%.3f s");
    BeginEdit();
    if (ImGui::IsItemDeactivatedAfterEdit()) c->duration = std::max(0.05, c->duration);
    EndEdit();

    ImGui::Text("In-point (source)");
    ImGui::SetNextItemWidth(-1);
    ImGui::InputDouble("##in", &c->inPoint, frame, frame * 10, "%.3f s");
    BeginEdit();
    if (ImGui::IsItemDeactivatedAfterEdit()) {
        c->inPoint = std::max(0.0, c->inPoint);
        if (c->media && c->media->duration > 0 && c->media->kind != MediaKind::Image)
            c->inPoint = std::min(c->inPoint, c->media->duration - 0.05);
    }
    EndEdit();

    ImGui::Text("Volume  %.0f%%", c->volume * 100.0);
    ImGui::SetNextItemWidth(-1);
    ImGui::SliderFloat("##vol", (float*)&c->volume, 0.0f, 2.0f, "%.2f");
    if (ImGui::IsItemActivated()) a.pushUndo();
    if (ImGui::IsItemEdited()) a.dirtyAudio = true;

    if (c->media && c->media->isVideoOrImage()) {
        ImGui::Text("Opacity  %.0f%%", c->opacity * 100.0);
        ImGui::SetNextItemWidth(-1);
        ImGui::SliderFloat("##op", (float*)&c->opacity, 0.0f, 1.0f, "%.2f");
        if (ImGui::IsItemActivated()) a.pushUndo();
    }

    ImGui::Separator();
    if (tr) ImGui::TextDisabled("On track: %s%s", tr->name.c_str(), tr->locked ? " (locked)" : "");

    ImGui::Spacing();
    if (ImGui::Button("Duplicate", ImVec2(-1, 0))) a.duplicateClip(c->id);
    ImGui::Spacing();
    ImGui::PushStyleColor(ImGuiCol_Button, IM_COL32(150, 45, 45, 220));
    if (ImGui::Button("Delete Clip", ImVec2(-1, 0))) a.deleteClip(c->id);
    ImGui::PopStyleColor();
}

// ---------------------------------------------------------------------------
// Preview + transport
// ---------------------------------------------------------------------------

void RenderPreview(App& a) {
    ImVec2 avail = ImGui::GetContentRegionAvail();
    avail.y -= 42;  // transport row
    if (avail.y < 40) avail.y = 40;

    // Clip to preview: topmost visible video track (index 0 is top)
    Clip* pick = nullptr;
    Track* pickTrack = nullptr;
    {
        double t = a.playhead;
        for (size_t i = 0; i < a.project.tracks.size(); ++i) {
            Track& trk = a.project.tracks[i];
            if (trk.type != TrackType::Video || trk.hidden) continue;
            Clip* found = nullptr;
            for (Clip& cc : trk.clips) {
                if (cc.media && cc.media->isVideoOrImage() && !cc.missing && t >= cc.start &&
                    t < cc.start + cc.duration)
                    found = &cc;  // last covering clip wins inside a track
            }
            if (found) {
                pick = found;
                pickTrack = &trk;
                break;  // topmost track wins
            }
        }
    }

    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 p0 = ImGui::GetCursorScreenPos();
    dl->AddRectFilled(p0, ImVec2(p0.x + avail.x, p0.y + avail.y), IM_COL32(5, 6, 9, 255));

    if (pick && pick->media) {
        double srcT = pick->inPoint + (a.playhead - pick->start);
        unsigned tex = GetMediaTexture(*pick->media, srcT);
        int mw = pick->media->width ? pick->media->width : 640;
        int mh = pick->media->height ? pick->media->height : 360;
        if (tex != 0) {
            float scale = std::min(avail.x / (float)mw, avail.y / (float)mh);
            scale = std::min(scale, 4.0f);
            float w = mw * scale, h = mh * scale;
            ImVec2 c(p0.x + (avail.x - w) * 0.5f, p0.y + (avail.y - h) * 0.5f);
            dl->AddImage(static_cast<ImTextureID>((intptr_t)tex), c, ImVec2(c.x + w, c.y + h));
        }
        char cap[512];
        std::snprintf(cap, sizeof(cap), "%s   %dx%d   %s", pick->media->name.c_str(), mw, mh,
                      pickTrack ? pickTrack->name.c_str() : "");
        dl->AddRectFilled(ImVec2(p0.x + 8, p0.y + avail.y - 30),
                          ImVec2(p0.x + 14 + ImGui::CalcTextSize(cap).x + 14,
                                 p0.y + avail.y - 8),
                          IM_COL32(0, 0, 0, 140), 4.0f);
        dl->AddText(ImVec2(p0.x + 15, p0.y + avail.y - 25), IM_COL32(226, 232, 240, 230), cap);
    } else {
        const char* msg = "No preview at the playhead";
        const char* msg2 = "Import media, then double-click it in the pool to add it";
        ImVec2 ts = ImGui::CalcTextSize(msg);
        dl->AddText(ImVec2(p0.x + (avail.x - ts.x) * 0.5f, p0.y + avail.y * 0.5f - 20),
                    IM_COL32(120, 132, 155, 255), msg);
        ts = ImGui::CalcTextSize(msg2);
        dl->AddText(ImVec2(p0.x + (avail.x - ts.x) * 0.5f, p0.y + avail.y * 0.5f + 4),
                    IM_COL32(90, 100, 120, 220), msg2);
    }

    {
        char tc[64];
        std::snprintf(tc, sizeof(tc), "%s", TimecodeString(a.playhead, a.project.fps).c_str());
        dl->AddText(ImVec2(p0.x + 12, p0.y + 10), IM_COL32(96, 165, 250, 255), tc);
    }

    ImGui::Dummy(avail);

    // ---- transport ----
    ImGui::Spacing();
    ImGui::BeginGroup();
    {
        float w = ImGui::GetContentRegionAvail().x;
        float bw = 46;
        float used = bw * 4 + 6 * 5 + 90 + 220;
        float off = std::max(0.0f, (w - used) * 0.5f);
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + off);

        if (ImGui::Button("|<", ImVec2(bw, 0))) {
            a.playhead = 0;
            if (a.playing) a.audio.play(0);
        }
        ImGui::SameLine();
        if (ImGui::Button("<<", ImVec2(bw, 0))) {
            a.playhead = std::max(0.0, a.playhead - 1.0);
            if (a.playing) a.audio.play(a.playhead);
        }
        ImGui::SameLine();
        if (a.playing) {
            if (ImGui::Button("Pause", ImVec2(bw + 24, 0))) a.transportPause();
        } else {
            if (ImGui::Button("Play", ImVec2(bw + 24, 0))) a.transportPlay();
        }
        ImGui::SameLine();
        if (ImGui::Button(">>", ImVec2(bw, 0))) {
            a.playhead = a.playhead + 1.0;
            if (a.playing) a.audio.play(a.playhead);
        }
        ImGui::SameLine();
        if (ImGui::Button(">|", ImVec2(bw, 0))) {
            a.playhead = a.projectDuration();
            if (a.playing) a.audio.play(a.playhead);
        }
        ImGui::SameLine();
        ImGui::Text(" %s / %s", TimecodeString(a.playhead, a.project.fps).c_str(),
                    TimecodeString(a.projectDuration(), a.project.fps).c_str());
        ImGui::SameLine();
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 8);
        ImGui::TextUnformatted("Vol");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(110);
        ImGui::SliderFloat("##master", &a.masterVolume, 0.0f, 1.5f, "%.2f");
    }
    ImGui::EndGroup();
}

// ---------------------------------------------------------------------------
// File browser (in-app, no native dependencies)
// ---------------------------------------------------------------------------

namespace {

std::string LowerExt(const fs::path& p) {
    std::string e = p.extension().string();
    if (!e.empty() && e[0] == '.') e.erase(0, 1);
    for (auto& ch : e) ch = (char)std::tolower((unsigned char)ch);
    return e;
}

const std::vector<std::string>& MediaExts() {
    static const std::vector<std::string> v = {
        "mp4", "mov", "mkv", "avi", "webm", "m4v", "mpg", "mpeg", "ts", "wmv", "flv", "ogv",
        "3gp", "mp3", "wav", "ogg", "flac", "m4a", "aac", "wma", "opus", "aiff",
        "png", "jpg", "jpeg", "bmp", "gif", "webp", "tif", "tiff", "tga"};
    return v;
}

struct BrowserSession {
    fs::path dir;
    std::vector<fs::path> dirs;
    std::vector<fs::path> files;
    std::set<std::string> selected;
    char saveName[256] = "myproject.vvproj";
    bool refresh = true;
    std::string err;
};

BrowserSession& BS() {
    static BrowserSession s;
    return s;
}

void RefreshDir(BrowserSession& s, bool importMode, bool saveMode) {
    s.dirs.clear();
    s.files.clear();
    std::error_code ec;
    for (fs::directory_iterator it(s.dir, ec), end; !ec && it != end; it.increment(ec)) {
        const fs::path& p = it->path();
        std::error_code ec2;
        if (it->is_directory(ec2)) {
            s.dirs.push_back(p);
            continue;
        }
        std::string ext = LowerExt(p);
        if (importMode) {
            for (const auto& x : MediaExts())
                if (x == ext) { s.files.push_back(p); break; }
        } else if (saveMode) {
            // while saving, show everything so existing projects are visible
            s.files.push_back(p);
        } else {
            if (ext == "vvproj") s.files.push_back(p);
        }
    }
    std::sort(s.dirs.begin(), s.dirs.end());
    std::sort(s.files.begin(), s.files.end());
    s.refresh = false;
}

void ApplyOpen(App& a, const std::string& pathStr) {
    Project np;
    std::string err;
    if (LoadProject(np, a.media, pathStr, err)) {
        a.project = std::move(np);
        a.projectPath = pathStr;
        a.selClipId = a.selTrackId = -1;
        a.playhead = 0;
        a.transportStop();
        a.dirtyAudio = true;
        a.notifyStatus("Project loaded");
        a.browserOpen = false;
    } else {
        BS().err = err;
    }
}

}  // namespace

void RenderFileBrowser(App& a) {
    if (!a.browserOpen) return;
    BrowserSession& s = BS();

    ImGui::SetNextWindowSize(ImVec2(680, 460), ImGuiCond_Appearing);
    ImGui::SetNextWindowPos(
        ImVec2(ImGui::GetIO().DisplaySize.x * 0.5f, ImGui::GetIO().DisplaySize.y * 0.5f),
        ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    const char* title = a.browserSaveMode ? "Save Project"
                        : a.browserImportMode ? "Import Media"
                                              : "Open Project";
    bool open = a.browserOpen;
    if (!ImGui::Begin(title, &open, ImGuiWindowFlags_NoSavedSettings)) {
        ImGui::End();
        if (!open) a.browserOpen = false;
        return;
    }

    if (s.refresh) {
        if (s.dir.empty()) {
            const char* home = getenv("USERPROFILE");
            if (!home) home = getenv("HOME");
            if (home) s.dir = fs::path(home);
        }
        std::error_code ec;
        if (s.dir.empty() || !fs::exists(s.dir, ec)) s.dir = fs::current_path(ec);
        if (a.browserSaveMode && !a.projectPath.empty()) {
            fs::path pp(a.projectPath);
            std::error_code ec2;
            if (fs::exists(pp.parent_path(), ec2)) s.dir = pp.parent_path();
            std::snprintf(s.saveName, sizeof(s.saveName), "%s", pp.filename().string().c_str());
        }
        RefreshDir(s, a.browserImportMode, a.browserSaveMode);
    }

    if (ImGui::Button("Up")) {
        std::error_code ec;
        if (s.dir.has_parent_path() && s.dir.parent_path() != s.dir) {
            s.dir = s.dir.parent_path();
            s.selected.clear();
            s.refresh = true;
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Refresh")) s.refresh = true;
    ImGui::SameLine();
    ImGui::TextDisabled("%s", s.dir.string().c_str());
    if (!s.err.empty()) {
        ImGui::SameLine();
        ImGui::TextColored(ImVec4(0.95f, 0.4f, 0.4f, 1.0f), "%s", s.err.c_str());
    }

    ImGui::BeginChild("list", ImVec2(0, -58), ImGuiChildFlags_Borders);
    {
        for (const fs::path& p : s.dirs) {
            std::string name = p.filename().string();
            std::string disp = "[D] " + name;
            if (ImGui::Selectable(disp.c_str(), false, ImGuiSelectableFlags_AllowDoubleClick)) {
                if (ImGui::IsMouseDoubleClicked(0)) {
                    s.dir = p;
                    s.selected.clear();
                    s.refresh = true;
                }
            }
        }
        for (const fs::path& p : s.files) {
            std::string name = p.filename().string();
            bool sel = s.selected.count(p.string()) > 0;
            if (ImGui::Selectable(name.c_str(), sel, ImGuiSelectableFlags_AllowDoubleClick)) {
                if (a.browserImportMode) {
                    if (sel) s.selected.erase(p.string());
                    else s.selected.insert(p.string());
                } else {
                    s.selected.clear();
                    s.selected.insert(p.string());
                    std::snprintf(s.saveName, sizeof(s.saveName), "%s", name.c_str());
                }
                if (ImGui::IsMouseDoubleClicked(0) && !a.browserSaveMode) {
                    if (a.browserImportMode) {
                        a.importFiles({p.string()});
                        a.browserOpen = false;
                    } else {
                        ApplyOpen(a, p.string());
                    }
                }
            }
        }
    }
    ImGui::EndChild();

    if (a.browserSaveMode) {
        ImGui::SetNextItemWidth(330);
        ImGui::InputText("##fname", s.saveName, sizeof(s.saveName));
        ImGui::SameLine();
    }

    const char* okLabel = a.browserSaveMode ? "Save" : (a.browserImportMode ? "Import" : "Open");
    int canOk = a.browserSaveMode ? (int)std::strlen(s.saveName) : (int)s.selected.size();
    ImGui::BeginDisabled(canOk == 0);
    if (ImGui::Button(okLabel, ImVec2(110, 0))) {
        s.err.clear();
        if (a.browserSaveMode) {
            fs::path out = s.dir / s.saveName;
            std::string fn = out.string();
            if (fn.find(".vvproj") == std::string::npos) fn += ".vvproj";
            std::string err;
            if (SaveProject(a.project, fn, err)) {
                a.projectPath = fn;
                a.notifyStatus("Project saved: " + BaseNameOf(fn));
                a.browserOpen = false;
            } else {
                s.err = err;
            }
        } else if (a.browserImportMode) {
            std::vector<std::string> files(s.selected.begin(), s.selected.end());
            a.importFiles(files);
            a.browserOpen = false;
        } else {
            ApplyOpen(a, *s.selected.begin());
        }
    }
    ImGui::EndDisabled();
    ImGui::SameLine();
    if (ImGui::Button("Cancel", ImVec2(110, 0))) a.browserOpen = false;
    ImGui::SameLine();
    if (a.browserImportMode) ImGui::TextDisabled("%d selected", (int)s.selected.size());

    ImGui::End();
    if (!open) a.browserOpen = false;
}
