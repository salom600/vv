// App.h - central editor state and panel entry points
#pragma once

#include <memory>
#include <string>
#include <vector>

#include "AudioEngine.h"
#include "Media.h"
#include "Project.h"

struct App {
    Project project;
    std::vector<std::shared_ptr<MediaFile>> media;  // media pool
    AudioEngine audio;

    // Selection
    int selClipId = -1;
    int selTrackId = -1;

    // Playback
    double playhead = 0.0;
    bool playing = false;
    float masterVolume = 1.0f;
    bool dirtyAudio = true;  // sources need rebuild

    // Undo/redo (snapshots of the track tree)
    std::vector<std::vector<Track>> undoStack, redoStack;
    void pushUndo();
    void doUndo();
    void doRedo();

    // Layout (resizable panels)
    float leftW = 250.0f, rightW = 300.0f, bottomH = 320.0f;

    // Timeline view state
    double pps = 60.0;  // pixels per second
    bool snap = true;
    float scrollX = 0.0f, scrollY = 0.0f;

    // Project / file browser state
    std::string projectPath;
    bool browserOpen = false;
    bool browserSaveMode = false;  // true = save project, false = open/import
    bool browserImportMode = false;
    bool confirmNewOpen = false;   // "unsaved changes" dialog
    bool aboutOpen = false;
    bool wantExit = false;
    std::string statusMessage;
    double statusUntil = 0.0;

    // --- operations ---
    std::shared_ptr<MediaFile> findMedia(const std::string& path) const;
    void importFiles(const std::vector<std::string>& paths);
    void insertMediaAtPlayhead(const std::shared_ptr<MediaFile>& m);
    void deleteClip(int clipId);
    void duplicateClip(int clipId);
    Clip* selectedClip(int* trackIdx = nullptr);
    void notifyStatus(const std::string& msg);

    void transportPlay();
    void transportPause();
    void transportStop();

    double projectDuration() const { return project.duration(); }

    // Renders one full frame of UI (called between ImGui::NewFrame/Render).
    void render();
};

// Panels / helpers implemented across the UI source files
void ApplyTheme();
void RenderTimeline(App& a);
void RenderMediaPanel(App& a);
void RenderProperties(App& a);
void RenderPreview(App& a);
void RenderFileBrowser(App& a);  // modal-ish overlay browser (open/save/import)

std::string TimecodeString(double seconds, double fps);
std::string BaseNameOf(const std::string& path);
