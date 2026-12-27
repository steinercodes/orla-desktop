# A development program, not an application of Orla: shows the common controls and changes the stored appearance.
qt_add_executable(orla_gallery main.cpp)
qt_add_qml_module(orla_gallery
    URI Orla.Gallery
    VERSION 1.0
    DEPENDENCIES QtQuick
    IMPORTS Orla Orla.Settings
    IMPORT_PATH ${QT_QML_OUTPUT_DIRECTORY}
    QML_FILES
        AppearancePage.qml
        ButtonsPage.qml
        ChoicesPage.qml
        FieldsPage.qml
        Heading.qml
        IconsPage.qml
        Main.qml
        Page.qml
        TextPage.qml
)
target_compile_definitions(orla_gallery PRIVATE ORLA_QML_DIR="${QT_QML_OUTPUT_DIRECTORY}")
target_link_libraries(orla_gallery PRIVATE Qt6::Quick)
add_dependencies(orla_gallery orla_ui orla_settingsplugin)
