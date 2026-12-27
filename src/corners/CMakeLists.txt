# The effect that rounds the content of windows (ADR 0002). It only loads in the version of KWin it was built with, so
# every update of KWin needs a new build.

# Found directly: KWin's own package would also require extra-cmake-modules.
find_path(KWIN_INCLUDE_DIR effect/offscreeneffect.h PATH_SUFFIXES kwin REQUIRED)
find_library(KWIN_LIBRARY kwin REQUIRED)

add_library(orla_corners MODULE
    content_area.cpp content_area.h
    corners_effect.cpp corners_effect.h
    corners_plugin.cpp
)
# The macro of KWin hides the class from the generator of Qt.
set_property(TARGET orla_corners APPEND PROPERTY AUTOMOC_MACRO_NAMES KWIN_EFFECT_FACTORY_SUPPORTED)
# KWin looks for effects in this directory of each plugin path, by the name of the file.
orla_kwin_plugin(orla_corners kwin/effects/plugins orla-corners)
qt_add_resources(orla_corners orla_corners_shaders PREFIX /orla FILES corners.frag)
target_include_directories(orla_corners SYSTEM PRIVATE ${KWIN_INCLUDE_DIR})
target_link_libraries(orla_corners PRIVATE
    ${KWIN_LIBRARY}
    KDecoration3::KDecoration
    KF6::ConfigCore
    KF6::CoreAddons
    KF6::WindowSystem
    Qt6::DBus
    Qt6::Quick
)

# For the tests.
qt_add_library(orla_content_area STATIC EXCLUDE_FROM_ALL content_area.cpp content_area.h)
target_include_directories(orla_content_area PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(orla_content_area PUBLIC Qt6::Gui)
