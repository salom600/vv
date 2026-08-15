cmake_minimum_required(VERSION 3.16)
project(vv-edit VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    # Static CRT so the produced .exe runs on any Windows machine without VC redist
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded")
    add_compile_options(/utf-8 /W3 /permissive-)
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
endif()

add_compile_definitions(SDL_MAIN_HANDLED)

# ---------------------------------------------------------------------------
# SDL2
# ---------------------------------------------------------------------------
set(SDL2_DIR "" CACHE PATH "Directory containing sdl2-config.cmake (SDL2 development package)")
find_package(SDL2 CONFIG QUIET)
set(VV_SDL2_TARGET "")
if(SDL2_FOUND AND TARGET SDL2::SDL2)
    set(VV_SDL2_TARGET SDL2::SDL2)
else()
    find_package(PkgConfig QUIET)
    if(PkgConfig_FOUND)
        pkg_check_modules(SDL2PC IMPORTED_TARGET sdl2)
    endif()
    if(TARGET PkgConfig::SDL2PC)
        set(VV_SDL2_TARGET PkgConfig::SDL2PC)
    endif()
endif()
if(NOT VV_SDL2_TARGET)
    message(FATAL_ERROR "SDL2 development files not found. Set -DSDL2_DIR=<path to SDL2 cmake folder>.")
endif()

# ---------------------------------------------------------------------------
# FFmpeg
# ---------------------------------------------------------------------------
set(FFMPEG_ROOT "" CACHE PATH "Root of an FFmpeg development package (contains include/ and lib/)")

function(vv_ffmpeg_libs outvar)
    set(_names avformat avcodec swscale swresample avutil)
    set(_libs "")
    if(FFMPEG_ROOT)
        foreach(_n ${_names})
            set(_found "")
            foreach(_cand
                    "${FFMPEG_ROOT}/lib/lib${_n}.dll.a"
                    "${FFMPEG_ROOT}/lib/${_n}.lib"
                    "${FFMPEG_ROOT}/lib/lib${_n}.a"
                    "${FFMPEG_ROOT}/lib/${_n}.so")
                if(_found STREQUAL "" AND EXISTS "${_cand}")
                    set(_found "${_cand}")
                endif()
            endforeach()
            if(_found STREQUAL "")
                message(FATAL_ERROR "FFmpeg library for ${_n} not found under ${FFMPEG_ROOT}/lib")
            endif()
            list(APPEND _libs "${_found}")
        endforeach()
        set(${outvar} "${_libs}" PARENT_SCOPE)
        set(VV_FFMPEG_INCLUDE "${FFMPEG_ROOT}/include" PARENT_SCOPE)
    else()
        find_package(PkgConfig REQUIRED)
        pkg_check_modules(FFMPEGPC IMPORTED_TARGET libavformat libavcodec libswscale libswresample libavutil)
        set(${outvar} "PkgConfig::FFMPEGPC" PARENT_SCOPE)
        set(VV_FFMPEG_INCLUDE "" PARENT_SCOPE)
    endif()
endfunction()

vv_ffmpeg_libs(VV_FFMPEG_LIBS)

find_package(OpenGL REQUIRED)

# ---------------------------------------------------------------------------
# Executable
# ---------------------------------------------------------------------------
add_executable(vv-edit
    src/main.cpp
    src/App.cpp
    src/Theme.cpp
    src/Media.cpp
    src/Project.cpp
    src/Timeline.cpp
    src/Panels.cpp
    src/AudioEngine.cpp
    external/imgui/imgui.cpp
    external/imgui/imgui_draw.cpp
    external/imgui/imgui_tables.cpp
    external/imgui/imgui_widgets.cpp
    external/imgui/backends/imgui_impl_sdl2.cpp
    external/imgui/backends/imgui_impl_opengl3.cpp
)

target_include_directories(vv-edit PRIVATE
    src
    external/imgui
    external/imgui/backends
)

target_link_libraries(vv-edit PRIVATE ${VV_SDL2_TARGET} OpenGL::GL ${VV_FFMPEG_LIBS})

if(VV_FFMPEG_INCLUDE)
    target_include_directories(vv-edit PRIVATE "${VV_FFMPEG_INCLUDE}")
endif()

if(UNIX AND NOT APPLE)
    # SDL2 headers may only be reachable via /usr/include/SDL2
    target_include_directories(vv-edit PRIVATE /usr/include/SDL2)
endif()

install(TARGETS vv-edit RUNTIME DESTINATION .)
