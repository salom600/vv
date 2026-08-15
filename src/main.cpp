// main.cpp - VV Edit entry point: SDL2 window, OpenGL context, Dear ImGui loop
#include <cstdio>
#include <string>

#include <SDL.h>
#include <SDL_opengl.h>

#include "imgui.h"
#include "backends/imgui_impl_opengl3.h"
#include "backends/imgui_impl_sdl2.h"

#include "App.h"

int main(int argc, char** argv) {
    (void)argc;
    (void)argv;

    SDL_SetMainReady();
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_TIMER) != 0) {
        std::fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);

    SDL_WindowFlags flags = (SDL_WindowFlags)(SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE |
                                              SDL_WINDOW_ALLOW_HIGHDPI | SDL_WINDOW_MAXIMIZED);
    SDL_Window* window = SDL_CreateWindow("VV Edit - Modern Video Editor",
                                          SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1680,
                                          940, flags);
    if (!window) {
        std::fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    SDL_GLContext gl = SDL_GL_CreateContext(window);
    if (!gl) {
        std::fprintf(stderr, "SDL_GL_CreateContext failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    SDL_GL_MakeCurrent(window, gl);
    SDL_GL_SetSwapInterval(1);  // vsync

    // ---- Dear ImGui ----
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.IniFilename = nullptr;  // no imgui.ini litter

    // Prefer the bundled font next to the executable, fall back to the default.
    // Load at UI size (17px) and text-overlay size (96px) for crisp large text.
    {
        std::string base = SDL_GetBasePath() ? SDL_GetBasePath() : "";
        std::string font = base + "assets/fonts/Roboto-Medium.ttf";
        bool ok = false;
        FILE* f = std::fopen(font.c_str(), "rb");
        if (f) {
            std::fclose(f);
            // Main UI font
            ok = io.Fonts->AddFontFromFileTTF(font.c_str(), 17.0f) != nullptr;
            // Large font for text clip overlays (96px for crisp rendering at various sizes)
            ImFontConfig cfg;
            cfg.OversampleH = 4;
            cfg.OversampleV = 2;
            io.Fonts->AddFontFromFileTTF(font.c_str(), 96.0f, &cfg);
            // Medium font for subtitle-style text
            io.Fonts->AddFontFromFileTTF(font.c_str(), 48.0f, &cfg);
        }
        if (!ok) io.Fonts->AddFontDefault();
    }

    ImGui_ImplSDL2_InitForOpenGL(window, gl);
    ImGui_ImplOpenGL3_Init("#version 130");
    ApplyTheme();

    // ---- app ----
    App app;
    app.project.ensureDefaultTracks();
    if (!app.audio.init())
        app.notifyStatus("Audio device unavailable - playback will be silent");

    bool running = true;
    while (running) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            ImGui_ImplSDL2_ProcessEvent(&ev);
            if (ev.type == SDL_QUIT) running = false;
            if (ev.type == SDL_WINDOWEVENT && ev.window.event == SDL_WINDOWEVENT_CLOSE &&
                ev.window.windowID == SDL_GetWindowID(window))
                running = false;
            if (ev.type == SDL_DROPFILE && ev.drop.file) {
                app.importFiles({std::string(ev.drop.file)});
                SDL_free(ev.drop.file);
            }
        }
        if (app.wantExit) running = false;

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL2_NewFrame();
        ImGui::NewFrame();

        try {
            app.render();
        } catch (const std::exception& e) {
            std::fprintf(stderr, "UI error (recovered): %s\n", e.what());
            app.notifyStatus("Recovered from an internal error");
        } catch (...) {
            std::fprintf(stderr, "UI error (recovered): unknown\n");
            app.notifyStatus("Recovered from an internal error");
        }

        ImGui::Render();
        int dw = 0, dh = 0;
        SDL_GL_GetDrawableSize(window, &dw, &dh);
        glViewport(0, 0, dw, dh);
        glClearColor(0.039f, 0.047f, 0.063f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        SDL_GL_SwapWindow(window);
    }

    app.audio.shutdown();
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();
    SDL_GL_DeleteContext(gl);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
