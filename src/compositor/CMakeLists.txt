# What the compositor tells of windows, virtual desktops, monitors and the keyboard.

qt_add_library(orla_compositor STATIC
    compositor_check.cpp compositor_check.h
    digit_keys.cpp digit_keys.h
    kwin_workspace.cpp kwin_workspace.h
    output_model.cpp output_model.h
    output_monitor.cpp output_monitor.h
    workspace.h
)
target_include_directories(orla_compositor PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(orla_compositor PUBLIC Qt6::Gui PRIVATE Qt6::DBus KF6::Screen PkgConfig::xkbcommon Plasma::KWaylandClient)
