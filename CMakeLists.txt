cmake_minimum_required(VERSION 3.28)
project(luviolVE VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(IMGUI_DIR ${CMAKE_SOURCE_DIR}/external/imgui)

find_package(SDL3 REQUIRED CONFIG)

set(FFMPEG_ROOT "${CMAKE_SOURCE_DIR}/external/ffmpeg")
set(ENV{PKG_CONFIG_PATH} "${FFMPEG_ROOT}/lib/pkgconfig")

find_package(PkgConfig REQUIRED)
pkg_check_modules(ffmpeg REQUIRED IMPORTED_TARGET
    libavformat
    libavcodec
    libavutil
    libswscale)

add_library(glad external/glad/src/gl.c)
target_include_directories(glad PUBLIC external/glad/include)

add_library(imgui
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
    ${IMGUI_DIR}/backends/imgui_impl_sdl3.cpp)
target_include_directories(imgui PUBLIC ${IMGUI_DIR} ${IMGUI_DIR}/backends)
target_link_libraries(imgui PUBLIC SDL3::SDL3)


include(cmake/Sanitizers.cmake)

if(NOT ENABLE_SANITIZERS)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/bin)
    set(SUBSYSTEM "WIN32")
else()
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/bin-debug)
    set(SUBSYSTEM)
endif()

add_executable(luviolVE ${SUBSYSTEM} 
    src/main.cpp
    src/application.cpp
    src/window.cpp
    src/editorUI.cpp
    src/editorController.cpp
    src/player.cpp
    src/demuxer.cpp
    src/videoDecoder.cpp
    src/videoRenderer.cpp
    src/audioDecoder.cpp
    src/fileDialog.cpp
)

target_compile_options(luviolVE PRIVATE -Wall -Wextra -Wpedantic)
target_include_directories(luviolVE PRIVATE include)
target_link_libraries(luviolVE PRIVATE glad imgui PkgConfig::ffmpeg SDL3::SDL3)

enable_sanitizer(luviolVE)