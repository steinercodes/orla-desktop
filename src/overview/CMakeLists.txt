# The effect that draws windows at the places of the overview (ADR 0009). As the corners, it only loads in the version of
# KWin that it was built with.

find_path(KWIN_INCLUDE_DIR effect/offscreeneffect.h PATH_SUFFIXES kwin REQUIRED)
find_library(KWIN_LIBRARY kwin REQUIRED)

add_library(orla_overview MODULE
    overview_effect.cpp overview_effect.h
    overview_plugin.cpp
    window_place.cpp window_place.h
)
# The macro of KWin hides the class from the generator of Qt.
set_property(TARGET orla_overview APPEND PROPERTY AUTOMOC_MACRO_NAMES KWIN_EFFECT_FACTORY_SUPPORTED)
orla_kwin_plugin(orla_overview kwin/effects/plugins orla-overview)
qt_add_resources(orla_overview orla_overview_shaders PREFIX /orla FILES smooth.frag)
target_include_directories(orla_overview SYSTEM PRIVATE ${KWIN_INCLUDE_DIR})
target_link_libraries(orla_overview PRIVATE
    ${KWIN_LIBRARY}
    KF6::ConfigCore
    KF6::CoreAddons
    KF6::WindowSystem
    Qt6::DBus
    Qt6::Quick
)

# For the tests.
qt_add_library(orla_window_place STATIC EXCLUDE_FROM_ALL window_place.cpp window_place.h)
target_include_directories(orla_window_place PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(orla_window_place PUBLIC Qt6::Core)
