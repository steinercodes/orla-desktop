# What applications ask to the desktop (specs 0009 and 0023). Everything but main.cpp is in a library, for the tests.

# Generated code, apart from the warnings of the project. The file of the protocol is of KDE: see docs/recursos-e-licencas.md.
qt_add_library(orla_screencast_protocol STATIC)
qt_generate_wayland_protocol_client_sources(orla_screencast_protocol
    PUBLIC_CODE
    FILES ${CMAKE_CURRENT_SOURCE_DIR}/protocols/zkde-screencast-unstable-v1.xml
)
target_include_directories(orla_screencast_protocol SYSTEM INTERFACE ${CMAKE_CURRENT_BINARY_DIR})
target_link_libraries(orla_screencast_protocol PUBLIC Qt6::WaylandClient)
# One of its arguments has the name of a type.
target_compile_options(orla_screencast_protocol PRIVATE -Wno-shadow)

qt_add_library(orla_portal_parts STATIC)
qt_add_qml_module(orla_portal_parts
    URI Orla.Portal
    VERSION 1.0
    DEPENDENCIES QtQuick
    IMPORTS Orla Orla.Settings Orla.Surfaces
    IMPORT_PATH ${QT_QML_OUTPUT_DIRECTORY}
    SOURCES
        access_portal.cpp access_portal.h
        active_share.cpp active_share.h
        app_chooser_portal.cpp app_chooser_portal.h
        choice.h
        choices.cpp choices.h
        consent_queue.cpp consent_queue.h
        file_chooser_portal.cpp file_chooser_portal.h
        inhibit_portal.cpp inhibit_portal.h
        last_folders.cpp last_folders.h
        notice_messenger.cpp notice_messenger.h
        notification_portal.cpp notification_portal.h
        permission_policy.cpp permission_policy.h
        requests.cpp requests.h
        screen_grabber.cpp screen_grabber.h
        screen_stream.cpp screen_stream.h
        screencast_portal.cpp screencast_portal.h
        screenshot_file.cpp screenshot_file.h
        screenshot_portal.cpp screenshot_portal.h
        settings_portal.cpp settings_portal.h
        shared_appearance.cpp shared_appearance.h
        sharing_notices.cpp sharing_notices.h
    QML_FILES
        qml/ChoiceRow.qml
        qml/ChoiceSection.qml
        qml/ConsentDialog.qml
        qml/ConsentWindow.qml
        qml/Main.qml
        qml/SharingNotice.qml
        qml/SharingWindow.qml
)
target_include_directories(orla_portal_parts PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(orla_portal_parts
    PUBLIC orla_compositor orla_files orla_launcher orla_screencast_protocol orla_services orla_settings Qt6::DBus Qt6::Quick
    PRIVATE KF6::ConfigCore KF6::Service PkgConfig::wayland_client Qt6::Concurrent
)
add_dependencies(orla_portal_parts orla_ui orla_settingsplugin)

qt_add_executable(orla_portal main.cpp)
orla_helper(orla_portal orla-portal)
target_link_libraries(orla_portal PRIVATE
    KF6::WindowSystem orla_app orla_appplugin orla_files orla_files_ui orla_files_uiplugin orla_icon_provider
    orla_portal_parts orla_portal_partsplugin orla_surfacesplugin)

# The bus starts it when an application asks for something.
set(files ${PROJECT_SOURCE_DIR}/resources/portal)
install(FILES ${files}/orla.portal DESTINATION share/xdg-desktop-portal/portals)
install(FILES ${files}/orla-portals.conf DESTINATION share/xdg-desktop-portal)
install(FILES ${files}/org.freedesktop.impl.portal.desktop.orla.service DESTINATION share/dbus-1/services)
install(FILES ${files}/orla-portal.service DESTINATION lib/systemd/user)
install(FILES ${PROJECT_SOURCE_DIR}/resources/programs/orla-portal.desktop DESTINATION share/applications)
