# Disposable proof for spec 0007. Not part of the Orla product build.
cmake_minimum_required(VERSION 3.25)
project(OrlaWindowEffect VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 6.11 REQUIRED COMPONENTS DBus Gui Quick Test)
find_package(KDecoration3 6.8 REQUIRED)
find_package(KF6CoreAddons 6.30 REQUIRED)
find_package(KF6Config 6.30 REQUIRED)
find_package(KF6GlobalAccel 6.30 REQUIRED)
find_package(KF6WindowSystem 6.30 REQUIRED)
# Found directly: KWin's own package would also require extra-cmake-modules.
find_path(KWIN_INCLUDE_DIR effect/offscreeneffect.h PATH_SUFFIXES kwin REQUIRED)
find_library(KWIN_LIBRARY kwin REQUIRED)
qt_standard_project_setup(REQUIRES 6.11)

add_compile_options(-Wall -Wextra -Wpedantic -Wshadow -Wconversion)

# Same start rule as the spec 0002 client: only ever run inside the nested session.
set(guard_dir ${CMAKE_CURRENT_SOURCE_DIR}/../nested-client/src)
qt_add_library(nested_session_guard STATIC ${guard_dir}/nested_session_guard.cpp)
target_include_directories(nested_session_guard PUBLIC ${guard_dir})
target_link_libraries(nested_session_guard PUBLIC Qt6::Core)

qt_add_library(shortcut_claim STATIC src/shortcut_claim.cpp src/shortcut_claim.h)
target_include_directories(shortcut_claim PUBLIC src)
target_link_libraries(shortcut_claim PUBLIC Qt6::Gui)

qt_add_executable(orla-shortcut
    src/main.cpp
    src/kde_shortcut_registry.cpp src/kde_shortcut_registry.h
)
target_link_libraries(orla-shortcut PRIVATE
    nested_session_guard
    shortcut_claim
    KF6::GlobalAccel
    Qt6::DBus
)

qt_add_library(client_area STATIC src/client_area.cpp src/client_area.h)
target_include_directories(client_area PUBLIC src)
target_link_libraries(client_area PUBLIC Qt6::Gui)
set_target_properties(client_area PROPERTIES POSITION_INDEPENDENT_CODE ON)

# KWin looks for effects and decorations in these subdirectories of every Qt plugin path.
set(plugin_dir ${CMAKE_CURRENT_BINARY_DIR}/plugins)
file(MAKE_DIRECTORY ${plugin_dir})
file(CREATE_LINK ${CMAKE_CURRENT_SOURCE_DIR}/../window-decoration/build/dev/plugins/org.kde.kdecoration3
    ${plugin_dir}/org.kde.kdecoration3 SYMBOLIC)

# Only loads in the KWin version it was built against; rebuild and retest after every update.
function(add_corners_effect name shader)
    add_library(${name} MODULE
        src/corners_effect.cpp src/corners_effect.h
        src/corners_plugin.cpp
    )
    set_target_properties(${name} PROPERTIES PREFIX "" LIBRARY_OUTPUT_DIRECTORY ${plugin_dir}/kwin/effects/plugins)
    set_source_files_properties(${shader} PROPERTIES QT_RESOURCE_ALIAS corners.frag)
    # The resource name must be unique, or the plugins would share the last generated file.
    qt_add_resources(${name} ${name}-shaders PREFIX /orla FILES ${shader})
    target_include_directories(${name} SYSTEM PRIVATE ${KWIN_INCLUDE_DIR})
    target_link_libraries(${name} PRIVATE
        client_area
        ${KWIN_LIBRARY}
        KDecoration3::KDecoration
        KF6::ConfigCore
        KF6::CoreAddons
        KF6::WindowSystem
        Qt6::DBus
        Qt6::Quick
    )
endfunction()

add_corners_effect(orla-proof-corners src/corners.frag)
# These two fail on purpose, to see what happens to the windows.
add_corners_effect(orla-proof-corners-broken src/broken.frag)
add_corners_effect(orla-proof-corners-foreign src/corners.frag)
target_compile_definitions(orla-proof-corners-foreign PRIVATE ORLA_FOREIGN_KWIN_VERSION)

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
