cmake_minimum_required(VERSION 3.16)
project(VideoEditor VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Find required packages
find_package(Qt6 COMPONENTS Core Gui Widgets Multimedia MultimediaWidgets QUIET)
if(NOT Qt6_FOUND)
    find_package(Qt5 5.15 COMPONENTS Core Gui Widgets Multimedia MultimediaWidgets REQUIRED)
endif()

# Source files
set(SOURCES
    src/main.cpp
    src/mainwindow.cpp
    src/timeline.cpp
    src/track.cpp
    src/mediaplayer.cpp
    src/videowidget.cpp
    src/propertiespanel.cpp
)

# Header files
set(HEADERS
    include/mainwindow.h
    include/timeline.h
    include/track.h
    include/mediaplayer.h
    include/videowidget.h
    include/propertiespanel.h
)

# Create executable
add_executable(VideoEditor ${SOURCES} ${HEADERS})

# Include directories
target_include_directories(VideoEditor PRIVATE 
    ${CMAKE_SOURCE_DIR}/include
)

# Link libraries
if(Qt6_FOUND)
    target_link_libraries(VideoEditor PRIVATE
        Qt6::Core
        Qt6::Gui
        Qt6::Widgets
        Qt6::Multimedia
        Qt6::MultimediaWidgets
    )
else()
    target_link_libraries(VideoEditor PRIVATE
        Qt5::Core
        Qt5::Gui
        Qt5::Widgets
        Qt5::Multimedia
        Qt5::MultimediaWidgets
    )
endif()

# Platform-specific settings
if(WIN32)
    target_compile_definitions(VideoEditor PRIVATE _CRT_SECURE_NO_WARNINGS)
    set_target_properties(VideoEditor PROPERTIES
        WIN32_EXECUTABLE TRUE
    )
elseif(APPLE)
    set_target_properties(VideoEditor PROPERTIES
        MACOSX_BUNDLE TRUE
    )
endif()

# Install rules
install(TARGETS VideoEditor
    BUNDLE DESTINATION .
    RUNTIME DESTINATION bin
)
