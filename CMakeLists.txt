cmake_minimum_required(VERSION 3.28...4.5)
project(luviolVE VERSION 0.1.0 LANGUAGES C CXX)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(Sanitizers)

find_package(SDL3 REQUIRED CONFIG)
find_package(FFMPEG REQUIRED)
add_subdirectory(external)

add_executable(luviolVE 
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

enable_sanitizers(luviolVE)

target_include_directories(luviolVE PRIVATE include)
target_include_directories(luviolVE SYSTEM PRIVATE ${FFMPEG_INCLUDE_DIRS})
target_link_directories(luviolVE PRIVATE ${FFMPEG_LIBRARY_DIRS})
target_compile_options(luviolVE PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/W4>
    $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall;-Wextra;-Wpedantic>
)
set_target_properties(luviolVE PROPERTIES
    CXX_EXTENSIONS OFF
    WIN32_EXECUTABLE "$<CONFIG:Release>"
)
target_compile_features(luviolVE PRIVATE cxx_std_20)
target_link_libraries(luviolVE PRIVATE
    glad::glad
    imgui::imgui
    SDL3::SDL3
    ${FFMPEG_LIBRARIES}
)

include(GNUInstallDirs)

install(TARGETS luviolVE
    RUNTIME_DEPENDENCY_SET deps
    RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
)

if (WIN32)
    cmake_path(GET CMAKE_CXX_COMPILER PARENT_PATH _mingw_bin)

    install(RUNTIME_DEPENDENCY_SET deps
        PRE_EXCLUDE_REGEXES "api-ms-.*" "ext-ms-.*"
        POST_EXCLUDE_REGEXES ".*[Ss][Yy][Ss][Tt][Ee][Mm]32[/\\\\].*\\.dll"
        DIRECTORIES
            "${_mingw_bin}"
            "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/bin"
        DESTINATION "${CMAKE_INSTALL_BINDIR}"    
    )
endif()