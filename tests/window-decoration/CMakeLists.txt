# Disposable proof for spec 0006. Not part of the Orla product build.
cmake_minimum_required(VERSION 3.25)
project(OrlaWindowDecoration VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 6.11 REQUIRED COMPONENTS Gui Test)
# The decoration API may change between minor releases; rebuild and retest after every KWin update.
find_package(KDecoration3 6.8 REQUIRED)
find_package(KF6CoreAddons 6.30 REQUIRED)
find_package(KF6Config 6.30 REQUIRED)
find_package(KF6WindowSystem 6.30 REQUIRED)
qt_standard_project_setup(REQUIRES 6.11)

add_compile_options(-Wall -Wextra -Wpedantic -Wshadow -Wconversion)

# Geometry, colors and shadow without any KWin dependency.
qt_add_library(window_frame STATIC
    src/frame_layout.cpp src/frame_layout.h
    src/frame_shadow.cpp src/frame_shadow.h
    src/frame_style.cpp src/frame_style.h
)
target_include_directories(window_frame PUBLIC src)
target_link_libraries(window_frame PUBLIC Qt6::Gui)
set_target_properties(window_frame PROPERTIES POSITION_INDEPENDENT_CODE ON)
# Drawn inside the compositor, so it must stay fast in debug builds too.
set_source_files_properties(src/frame_shadow.cpp PROPERTIES COMPILE_OPTIONS -O2)

# KWin looks for decorations in this subdirectory of every Qt plugin path.
set(plugin_dir ${CMAKE_CURRENT_BINARY_DIR}/plugins/org.kde.kdecoration3)

function(add_decoration name)
    add_library(${name} MODULE ${ARGN})
    set_target_properties(${name} PROPERTIES PREFIX "" LIBRARY_OUTPUT_DIRECTORY ${plugin_dir})
    target_link_libraries(${name} PRIVATE
        window_frame
        KDecoration3::KDecoration
        KF6::ConfigCore
        KF6::CoreAddons
        KF6::WindowSystem
    )
endfunction()

add_decoration(org.orla.proof.decoration
    src/caption_button.cpp src/caption_button.h
    src/orla_decoration.cpp src/orla_decoration.h
)
# Fails on purpose, to see what KWin does with windows whose decoration cannot start.
add_decoration(org.orla.proof.refusing src/refusing_decoration.cpp)

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
