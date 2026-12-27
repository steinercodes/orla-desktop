# The installed applications: what they are, how to find them and how to open them.
qt_add_library(orla_launcher STATIC
    app_catalog.cpp app_catalog.h
    app_identity.cpp app_identity.h
    app_search.cpp app_search.h
    application.h
    autostart.cpp autostart.h
    default_applications.cpp default_applications.h
    launch_command.cpp launch_command.h
    open_application.cpp open_application.h
    own_group.cpp own_group.h
)
set_target_properties(orla_launcher PROPERTIES POSITION_INDEPENDENT_CODE ON) # For the library of files.
target_include_directories(orla_launcher PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(orla_launcher
    PUBLIC Qt6::Core
    PRIVATE KF6::ConfigCore KF6::CoreAddons KF6::KIOCore KF6::Service Qt6::DBus
)

# Their icons, only for the programs that have an interface.
qt_add_library(orla_icon_provider STATIC icon_provider.cpp icon_provider.h)
target_include_directories(orla_icon_provider PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(orla_icon_provider PUBLIC Qt6::Quick)
