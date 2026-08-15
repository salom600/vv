// App.cpp - editor state, operations, main layout and transport
#include <algorithm>
#include <cmath>
#include <cstdio>

#include "App.h"
#include "imgui.h"

std::string BaseNameOf(const std::string& path) {
    size_t slash = path.find_last_of("/\\");
    return slash == std::string::npos ? path : path.substr(slash + 1);
}

// ---------------------------------------------------------------------------
// Undo / redo (track-tree snapshots)
// ---------------------------------------------------------------------------

void App::pushUndo() {
    undoStack.push_back(project.tracks);
    if (undoStack.size() > 80) undoStack.erase(undoStack.begin());
    redoStack.clear();
}

void App::doUndo() {
    if (undoStack.empty()) return;
    redoStack.push_back(project.tracks);
    project.tracks = undoStack.back();
    undoStack.pop_back();
    project.sortClips();
    if (project.findClip(selClipId) == nullptr) selClipId = -1;
    if (project.trackIndexById(selTrackId) < 0) selTrackId = -1;
    dirtyAudio = true;
}

void App::doRedo() {
    if (redoStack.empty()) return;
    undoStack.push_back(project.tracks);
    project.tracks = redoStack.back();
    redoStack.pop_back();
    project.sortClips();
    if (project.findClip(selClipId) == nullptr) selClipId = -1;
    if (project.trackIndexById(selTrackId) < 0) selTrackId = -1;
    dirtyAudio = true;
}

// ---------------------------------------------------------------------------
// Media / clip operations
// ---------------------------------------------------------------------------

std::shared_ptr<MediaFile> App::findMedia(const std::string& path) const {
    for (const auto& m : media)
        if (m && m->path == path) return m;
    return nullptr;
}

void App::notifyStatus(const std::string& msg) {
    statusMessage = msg;
    statusUntil = ImGui::GetTime() + 4.0;
}

void App::importFiles(const std::vector<std::string>& paths) {
    int added = 0, failed = 0;
    for (const std::string& p : paths) {
        if (findMedia(p)) continue;
        try {
            auto m = ProbeMediaFile(p);
            if (!m->error.empty()) {
                failed++;
                media.push_back(m);  // keep placeholder so clips can re-attach
            } else {
                added++;
                media.push_back(m);
            }
        } catch (...) {
            failed++;
        }
    }
    if (added && !failed) notifyStatus("Imported " + std::to_string(added) + " file(s)");
    else if (added && failed) notifyStatus("Imported " + std::to_string(added) + ", failed " + std::to_string(failed));
    else if (failed) notifyStatus("Import failed for " + std::to_string(failed) + " file(s)");
    else notifyStatus("Nothing new to import");
}

void App::insertMediaAtPlayhead(const std::shared_ptr<MediaFile>& m) {
    if (!m) return;
    pushUndo();
    project.ensureDefaultTracks();

    // first existing compatible, unlocked track
    int ti = -1;
    for (size_t i = 0; i < project.tracks.size(); ++i) {
        if (project.tracks[i].acceptsMedia(m)) { ti = (int)i; break; }
    }
    if (ti < 0) {
        TrackType type = m->isVideoOrImage() ? TrackType::Video : TrackType::Audio;
        project.addTrack(type);
        for (int i = (int)project.tracks.size() - 1; i >= 0; --i) {
            if (project.tracks[i].type == type) { ti = i; break; }
        }
    }
    if (ti < 0) return;

    Clip c;
    c.id = project.nextClipId++;
    c.mediaPath = m->path;
    c.media = m;
    c.missing = !m->error.empty();
    c.start = playhead;
    c.duration = m->defaultClipDuration();
    project.tracks[ti].clips.push_back(c);
    project.sortClips();
    selClipId = c.id;
    selTrackId = project.tracks[ti].id;
    dirtyAudio = true;
}

void App::deleteClip(int clipId) {
    int ti = -1;
    if (!project.findClip(clipId, &ti)) return;
    pushUndo();
    auto& clips = project.tracks[ti].clips;
    for (size_t j = 0; j < clips.size(); ++j) {
        if (clips[j].id == clipId) {
            clips.erase(clips.begin() + j);
            break;
        }
    }
    if (selClipId == clipId) selClipId = -1;
    project.sortClips();
    dirtyAudio = true;
}

void App::duplicateClip(int clipId) {
    int ti = -1;
    Clip* src = project.findClip(clipId, &ti);
    if (!src || ti < 0) return;
    pushUndo();
    Clip c = *src;
    c.id = project.nextClipId++;
    c.start = src->start + src->duration;
    project.tracks[ti].clips.push_back(c);
    project.sortClips();
    selClipId = c.id;
    dirtyAudio = true;
}

// Razor tool: split a clip at the current playhead position
void App::splitClipAtPlayhead(int clipId) {
    splitClipAtTime(clipId, playhead);
}

// Razor tool: split a clip at an arbitrary time (seconds from timeline start)
void App::splitClipAtTime(int clipId, double splitTime) {
    int ti = -1;
    Clip* src = project.findClip(clipId, &ti);
    if (!src || ti < 0) return;
    if (src->start >= splitTime || src->start + src->duration <= splitTime) return;
    if (splitTime - src->start < 0.05 || src->start + src->duration - splitTime < 0.05) return;

    pushUndo();
    Clip left = *src;
    Clip right = *src;
    right.id = project.nextClipId++;

    double splitDur = splitTime - src->start;
    left.duration = splitDur;

    right.start = splitTime;
    right.duration = src->duration - splitDur;
    if (!src->isText && src->media && src->media->kind != MediaKind::Image) {
        right.inPoint = src->inPoint + splitDur;
    }

    // Replace src with left, append right
    auto& clips = project.tracks[ti].clips;
    for (size_t j = 0; j < clips.size(); ++j) {
        if (clips[j].id == clipId) {
            clips[j] = left;
            break;
        }
    }
    clips.push_back(right);
    project.sortClips();
    selClipId = right.id;
    dirtyAudio = true;
    notifyStatus("Clip split");
}

// Text tool: create a new text clip on a video track
void App::addTextClip(double startTime, int trackIdx) {
    if (trackIdx < 0 || trackIdx >= (int)project.tracks.size()) return;
    Track& t = project.tracks[trackIdx];
    if (t.type != TrackType::Video || t.locked) return;

    pushUndo();
    Clip c;
    c.id = project.nextClipId++;
    c.isText = true;
    c.text = "Double-click to edit";
    c.fontSize = 48.0f;
    c.textColor = 0xFFFFFFFF;
    c.bgColor = 0x00000000;
    c.textPos = (int)TextPosition::Center;
    c.start = std::max(0.0, startTime);
    c.duration = 5.0;
    c.opacity = 1.0;
    c.transitionIn = 0.0;
    c.transitionOut = 0.0;
    t.clips.push_back(c);
    project.sortClips();
    selClipId = c.id;
    selTrackId = t.id;
    dirtyAudio = true;
    notifyStatus("Text clip added");
}

Clip* App::selectedClip(int* trackIdx) { return project.findClip(selClipId, trackIdx); }

// ---------------------------------------------------------------------------
// Transport
// ---------------------------------------------------------------------------

void App::transportPlay() {
    if (projectDuration() <= 0.01) {
        notifyStatus("Timeline is empty - import media and add clips first");
        return;
    }
    if (playhead >= projectDuration() - 0.001) playhead = 0.0;
    audio.rebuildSources(project);
    audio.play(playhead);
    playing = true;
}

void App::transportPause() {
    audio.pause();
    playing = false;
}

void App::transportStop() {
    audio.pause();
    playing = false;
    playhead = 0.0;
}

// ---------------------------------------------------------------------------
// Layout helpers
// ---------------------------------------------------------------------------

namespace {

bool VSplitter(float& width) {
    ImGui::SameLine(0, 0);
    ImGui::PushStyleColor(ImGuiCol_Button, IM_COL32(0, 0, 0, 0));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, IM_COL32(59, 130, 246, 120));
    ImGui::Button("##vsplit", ImVec2(4.0f, -1.0f));
    ImGui::PopStyleColor(2);
    bool active = ImGui::IsItemActive();
    if (active) width += ImGui::GetIO().MouseDelta.x;
    width = std::min(std::max(width, 150.0f), 520.0f);
    return active;
}

bool HSplitter(float& height) {
    ImGui::PushStyleColor(ImGuiCol_Button, IM_COL32(0, 0, 0, 0));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, IM_COL32(59, 130, 246, 120));
    ImGui::Button("##hsplit", ImVec2(-1.0f, 4.0f));
    ImGui::PopStyleColor(2);
    bool active = ImGui::IsItemActive();
    if (active) height -= ImGui::GetIO().MouseDelta.y;
    height = std::min(std::max(height, 140.0f), 700.0f);
    return active;
}

}  // namespace

// ---------------------------------------------------------------------------
// Main frame
// ---------------------------------------------------------------------------

void App::render() {
    ImGuiIO& io = ImGui::GetIO();
    project.ensureDefaultTracks();
    audio.setMasterVolume(masterVolume);

    if (playing) {
        playhead += io.DeltaTime;
        double end = projectDuration();
        if (playhead >= end) {
            playhead = end;
            transportPause();
        }
        if (dirtyAudio) {
            audio.rebuildSources(project);
            dirtyAudio = false;
        }
    }

    // ---- keyboard shortcuts ----
    if (!io.WantTextInput) {
        if (ImGui::IsKeyPressed(ImGuiKey_Space, false)) {
            if (playing) transportPause();
            else transportPlay();
        }
        if (ImGui::IsKeyPressed(ImGuiKey_Delete, false) && selClipId >= 0) deleteClip(selClipId);
        if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_Z, false)) doUndo();
        if (io.KeyCtrl && (ImGui::IsKeyPressed(ImGuiKey_Y, false) ||
                           ImGui::IsKeyPressed(ImGuiKey_R, false)))
            doRedo();
        if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_D, false) && selClipId >= 0)
            duplicateClip(selClipId);
        if (ImGui::IsKeyPressed(ImGuiKey_Home, false)) {
            playhead = 0;
            if (playing) audio.play(0);
        }
        if (ImGui::IsKeyPressed(ImGuiKey_End, false)) {
            playhead = projectDuration();
            if (playing) audio.play(playhead);
        }
        double frame = 1.0 / std::max(project.fps, 1.0);
        if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow, true)) {
            playhead = std::max(0.0, playhead - (io.KeyShift ? 1.0 : frame));
            if (playing) audio.play(playhead);
        }
        if (ImGui::IsKeyPressed(ImGuiKey_RightArrow, true)) {
            playhead = std::min(projectDuration() + 5.0, playhead + (io.KeyShift ? 1.0 : frame));
            if (playing) audio.play(playhead);
        }
        // Tool selection shortcuts (V=Select, B=Razor/Blade, T=Trim, Y=Text)
        if (ImGui::IsKeyPressed(ImGuiKey_V, false)) activeTool = Tool::Select;
        if (ImGui::IsKeyPressed(ImGuiKey_B, false)) activeTool = Tool::Razor;
        if (ImGui::IsKeyPressed(ImGuiKey_T, false)) activeTool = Tool::Trim;
        if (ImGui::IsKeyPressed(ImGuiKey_Y, false)) activeTool = Tool::Text;
        // S = Split at playhead (Razor shortcut)
        if (ImGui::IsKeyPressed(ImGuiKey_S, false) && selClipId >= 0)
            splitClipAtPlayhead(selClipId);
    }

    // ---- fullscreen window ----
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(io.DisplaySize);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(6, 6));
    ImGuiWindowFlags wf = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                          ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoBringToFrontOnFocus |
                          ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_MenuBar |
                          ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoCollapse;
    ImGui::Begin("##vvmain", nullptr, wf);

    // ---- menu bar ----
    if (ImGui::BeginMenuBar()) {
        if (ImGui::BeginMenu("File")) {
            if (ImGui::MenuItem("New Project")) {
                if (projectDuration() > 0 || !media.empty()) confirmNewOpen = true;
                else {
                    project = Project();
                    media.clear();
                    selClipId = selTrackId = -1;
                    projectPath.clear();
                    transportStop();
                    notifyStatus("New project created");
                }
            }
            if (ImGui::MenuItem("Open Project...", "Ctrl+O")) {
                if (projectDuration() > 0 || !media.empty()) confirmNewOpen = true;
                else {
                    browserOpen = true;
                    browserSaveMode = false;
                    browserImportMode = false;
                }
            }
            ImGui::Separator();
            if (ImGui::MenuItem("Save Project", "Ctrl+S", false, !projectPath.empty())) {
                std::string err;
                if (SaveProject(project, projectPath, err)) notifyStatus("Project saved");
                else notifyStatus(err);
            }
            if (ImGui::MenuItem("Save Project As...")) {
                browserOpen = true;
                browserSaveMode = true;
                browserImportMode = false;
            }
            ImGui::Separator();
            if (ImGui::MenuItem("Import Media...", "Ctrl+I")) {
                browserOpen = true;
                browserSaveMode = false;
                browserImportMode = true;
            }
            ImGui::Separator();
            if (ImGui::MenuItem("Exit")) wantExit = true;
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Edit")) {
            if (ImGui::MenuItem("Undo", "Ctrl+Z", false, !undoStack.empty())) doUndo();
            if (ImGui::MenuItem("Redo", "Ctrl+Y", false, !redoStack.empty())) doRedo();
            ImGui::Separator();
            if (ImGui::MenuItem("Duplicate Clip", "Ctrl+D", false, selClipId >= 0))
                duplicateClip(selClipId);
            if (ImGui::MenuItem("Delete Clip", "Del", false, selClipId >= 0)) deleteClip(selClipId);
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Help")) {
            if (ImGui::MenuItem("About VV Edit")) aboutOpen = true;
            ImGui::EndMenu();
        }
        ImGui::SameLine();
        ImGui::TextDisabled("  %s%s", project.name.c_str(),
                            projectPath.empty() ? "" : "  (unsaved path)");
        ImGui::EndMenuBar();
    }

    // keyboard menu shortcuts
    if (!io.WantTextInput) {
        if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_S, false) && !projectPath.empty()) {
            std::string err;
            if (SaveProject(project, projectPath, err)) notifyStatus("Project saved");
        }
        if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_O, false)) {
            if (projectDuration() == 0 && media.empty()) {
                browserOpen = true;
                browserSaveMode = false;
                browserImportMode = false;
            }
        }
        if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_I, false)) {
            browserOpen = true;
            browserSaveMode = false;
            browserImportMode = true;
        }
    }

    // ---- body ----
    ImVec2 avail = ImGui::GetContentRegionAvail();

    ImGui::BeginChild("mediapool", ImVec2(leftW, avail.y), ImGuiChildFlags_Borders);
    RenderMediaPanel(*this);
    ImGui::EndChild();

    VSplitter(leftW);

    ImGui::SameLine(0, 0);
    float centerW = ImGui::GetContentRegionAvail().x - rightW - 4;
    ImGui::BeginChild("center", ImVec2(centerW, avail.y), ImGuiChildFlags_None);
    {
        float previewH = ImGui::GetContentRegionAvail().y - bottomH - 4;
        if (previewH < 120) previewH = 120;
        ImGui::BeginChild("preview", ImVec2(0, previewH), ImGuiChildFlags_Borders);
        RenderPreview(*this);
        ImGui::EndChild();

        HSplitter(bottomH);

        ImGui::BeginChild("timeline", ImVec2(0, 0), ImGuiChildFlags_Borders);
        RenderTimeline(*this);
        ImGui::EndChild();
    }
    ImGui::EndChild();

    ImGui::SameLine(0, 0);
    ImGui::BeginChild("properties", ImVec2(rightW, avail.y), ImGuiChildFlags_Borders);
    RenderProperties(*this);
    ImGui::EndChild();

    ImGui::End();
    ImGui::PopStyleVar(3);

    // ---- overlays / dialogs ----
    RenderFileBrowser(*this);

    if (confirmNewOpen) {
        ImGui::OpenPopup("Unsaved work");
        confirmNewOpen = false;
        // open the browser right after the user accepts
    }
    ImGui::SetNextWindowSize(ImVec2(360, 0));
    if (ImGui::BeginPopupModal("Unsaved work", nullptr,
                               ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoMove)) {
        ImGui::Text("The current project has content.");
        ImGui::Text("Continue and discard unsaved changes?");
        ImGui::Spacing();
        if (ImGui::Button("Continue")) {
            ImGui::CloseCurrentPopup();
            project = Project();
            media.clear();
            selClipId = selTrackId = -1;
            projectPath.clear();
            transportStop();
            browserOpen = true;
            browserSaveMode = false;
            browserImportMode = false;
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel")) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }

    if (aboutOpen) ImGui::OpenPopup("About");
    ImGui::SetNextWindowSize(ImVec2(380, 0));
    if (ImGui::BeginPopupModal("About", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("VV Edit %s", "1.0.0");
        ImGui::Separator();
        ImGui::TextWrapped("A modern multi-track video editor.");
        ImGui::TextWrapped("Built with C++17, SDL2, Dear ImGui and FFmpeg.");
        ImGui::Spacing();
        if (ImGui::Button("Close")) {
            aboutOpen = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    // status toast
    if (statusUntil > ImGui::GetTime() && !statusMessage.empty()) {
        float tw = ImGui::CalcTextSize(statusMessage.c_str()).x;
        ImVec2 pos(io.DisplaySize.x - 20.0f - tw, io.DisplaySize.y - 44.0f);
        ImVec2 a(pos.x - 10.0f, pos.y - 6.0f);
        ImVec2 b(pos.x + tw + 10.0f, pos.y + 18.0f);
        ImGui::GetForegroundDrawList()->AddRectFilled(a, b, IM_COL32(20, 24, 32, 220), 6.0f);
        ImGui::GetForegroundDrawList()->AddText(pos, IM_COL32(226, 232, 240, 255),
                                                statusMessage.c_str());
    }
}
