# Windows that are parts of the desktop: position, reserved space, shape and glass.
pkg_check_modules(WAYLAND_PROTOCOLS REQUIRED wayland-protocols>=1.45)
pkg_get_variable(WAYLAND_PROTOCOLS_DIR wayland-protocols pkgdatadir)

# Generated code, apart from the warnings of the project.
qt_add_library(orla_background_effect STATIC)
qt_generate_wayland_protocol_client_sources(orla_background_effect
    PUBLIC_CODE
    FILES ${WAYLAND_PROTOCOLS_DIR}/staging/ext-background-effect/ext-background-effect-v1.xml
)
target_include_directories(orla_background_effect SYSTEM INTERFACE ${CMAKE_CURRENT_BINARY_DIR})
target_link_libraries(orla_background_effect PUBLIC Qt6::WaylandClient)

qt_add_library(orla_surfaces STATIC)
qt_add_qml_module(orla_surfaces
    URI Orla.Surfaces
    VERSION 1.0
    DEPENDENCIES QtQuick
    SOURCES
        blur_capability.cpp blur_capability.h
        layer_shell.cpp layer_shell.h
        layer_surface.cpp layer_surface.h
        reservation.cpp reservation.h
        rounded_region.cpp rounded_region.h
        window_glass.cpp window_glass.h
        window_shape.cpp window_shape.h
)
target_include_directories(orla_surfaces PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(orla_surfaces
    PUBLIC Qt6::Quick
    PRIVATE KF6::WindowSystem LayerShellQt::Interface orla_background_effect
)
