# The global shortcuts of Orla and where they are kept, for the shell that gives them and the settings that change them.
qt_add_library(orla_shortcuts STATIC
    kde_shortcut_registry.cpp kde_shortcut_registry.h
    shortcut_registry.h
    shortcut_table.cpp shortcut_table.h
)
target_include_directories(orla_shortcuts PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(orla_shortcuts
    PUBLIC orla_compositor Qt6::Gui
    PRIVATE KF6::GlobalAccel Qt6::DBus
)
