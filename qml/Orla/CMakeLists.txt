# The visual module of every Orla program: tokens, text, symbols and controls. The plugin is the whole library, so
# programs only need the import path.
set(qml_files
    AccountFace.qml
    AppIcon.qml
    ApplicationIcon.qml
    BatterySymbol.qml
    Button.qml
    CardGrid.qml
    ChoiceCard.qml
    ColorTransition.qml
    ContentSheet.qml
    DialogBody.qml
    DialogCard.qml
    FaceChoice.qml
    FieldMenu.qml
    FocusKeeper.qml
    FocusRing.qml
    Glass.qml
    Icon.qml
    IconButton.qml
    IconPaths.qml
    InnerLine.qml
    KeyButton.qml
    KeyCap.qml
    Label.qml
    LevelSlider.qml
    LayeredShadow.qml
    MenuContent.qml
    MenuItemButton.qml
    OuterShadow.qml
    PopAnimation.qml
    PopupMenu.qml
    RoundedClip.qml
    ScrollBar.qml
    SearchField.qml
    SegmentedControl.qml
    SelectButton.qml
    SettingsGroup.qml
    SettingsRow.qml
    ShadedLabel.qml
    SideItem.qml
    Slider.qml
    SoftShade.qml
    Spinner.qml
    Swatch.qml
    Switch.qml
    TextArea.qml
    TextColumn.qml
    TextCursor.qml
    TextField.qml
    TextLine.qml
    Theme.qml
    Tile.qml
)
set_source_files_properties(Theme.qml IconPaths.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

file(GLOB icons RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} CONFIGURE_DEPENDS icons/*.svg)

qt_add_qml_module(orla_ui
    URI Orla
    VERSION 1.0
    PLUGIN_TARGET orla_ui
    CLASS_NAME OrlaPlugin
    NO_GENERATE_PLUGIN_SOURCE
    SOURCES plugin.cpp
    QML_FILES ${qml_files}
    RESOURCES
        fonts/JetBrainsMono.ttf
        fonts/Onest.ttf
        ${icons}
)
qt_add_shaders(orla_ui orla_ui_shaders PREFIX /qt/qml/Orla FILES shaders/outer_shadow.frag shaders/soft_shade.frag)
target_link_libraries(orla_ui PRIVATE Qt6::Quick)

# The texts of every module and program. tools/update_translations.py keeps the file up to date.
qt_add_lrelease(TS_FILES ${PROJECT_SOURCE_DIR}/resources/translations/orla_pt_BR.ts QM_FILES_OUTPUT_VARIABLE qm_files)
qt_add_resources(orla_ui orla_translations PREFIX /i18n BASE ${CMAKE_CURRENT_BINARY_DIR} FILES ${qm_files})
orla_shared_module(orla_ui orla_ui Orla)
# The fonts are inside of the module.
install(FILES
    ${PROJECT_SOURCE_DIR}/design/fontes/LICENCA-jetbrains-mono.txt
    ${PROJECT_SOURCE_DIR}/design/fontes/LICENCA-onest.txt
    DESTINATION share/licenses/orla-desktop
)
