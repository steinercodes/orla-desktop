# The login screen (ADR 0017), for greetd. Everything but main.cpp is in a library, for the tests. Its scene is the one of
# the lock, as it is, with another conversation.
file(GLOB_RECURSE scene CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/src/lock/package/contents/lockscreen/*.qml
    ${PROJECT_SOURCE_DIR}/src/lock/package/contents/lockscreen/qmldir
    ${PROJECT_SOURCE_DIR}/src/lock/package/contents/lockscreen/scene/qmldir)

set_source_files_properties(qml/Login.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
qt_add_library(orla_login_parts STATIC)
qt_add_qml_module(orla_login_parts
    URI Orla.Login
    VERSION 1.0
    DEPENDENCIES QtQuick
    IMPORTS Orla Orla.Services Orla.Settings Orla.Surfaces
    IMPORT_PATH ${QT_QML_OUTPUT_DIRECTORY}
    SOURCES
        ${PROJECT_SOURCE_DIR}/src/shell/idle_screen.cpp ${PROJECT_SOURCE_DIR}/src/shell/idle_screen.h
        greetd_client.cpp greetd_client.h
        login_conversation.cpp login_conversation.h
        session_list.cpp session_list.h
    QML_FILES
        qml/Login.qml
        qml/LoginContent.qml
        qml/LoginWindow.qml
        qml/Main.qml
)
qt_add_resources(orla_login_parts lock_scene
    PREFIX /orla
    BASE ${PROJECT_SOURCE_DIR}/src/lock/package/contents
    FILES ${scene}
)
target_include_directories(orla_login_parts PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} ${PROJECT_SOURCE_DIR}/src/shell)
target_link_libraries(orla_login_parts
    PUBLIC KF6::ScreenDpms orla_services orla_settings Qt6::Network Qt6::Quick
    PRIVATE KF6::ConfigCore KF6::CoreAddons KF6::IdleTime
)
add_dependencies(orla_login_parts orla_ui orla_settingsplugin)

qt_add_executable(orla_login main.cpp)
orla_helper(orla_login orla-login)
target_link_libraries(orla_login PRIVATE orla_compositor orla_login_parts orla_login_partsplugin orla_surfacesplugin)
