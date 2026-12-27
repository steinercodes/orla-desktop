# The program that a person sees as Orla. Everything but main.cpp is in a library, for the tests.

# The layouts of the panel are the ones that the script of the compositor knows.
set(rules ${PROJECT_SOURCE_DIR}/kwin/scripts/orla-windows/contents/ui/rules.mjs)
set_source_files_properties(${rules} PROPERTIES QT_RESOURCE_ALIAS qml/rules.mjs QT_QML_SKIP_QMLDIR_ENTRY TRUE)

qt_add_library(orla_shell_ui STATIC)
qt_add_qml_module(orla_shell_ui
    URI Orla.Shell
    VERSION 1.0
    DEPENDENCIES QtQuick
    IMPORTS Orla Orla.Calendar Orla.Files Orla.Notices Orla.Services Orla.Settings Orla.Surfaces
    IMPORT_PATH ${QT_QML_OUTPUT_DIRECTORY}
    SOURCES
        app_entry.cpp app_entry.h
        clipboard_program.cpp clipboard_program.h
        departure.cpp departure.h
        entry_model.h
        folder_shower.cpp folder_shower.h
        icon_places.cpp icon_places.h
        idle_screen.cpp idle_screen.h
        lock_appearance.cpp lock_appearance.h
        lock_place.cpp lock_place.h
        notice_commands.cpp notice_commands.h
        overview.cpp overview.h
        overview_layout.cpp overview_layout.h
        overview_screen.cpp overview_screen.h
        pointer_size.cpp pointer_size.h
        screen_layout.cpp screen_layout.h
        shell.cpp shell.h
        shell_commands.cpp shell_commands.h
        shortcuts.cpp shortcuts.h
        window_places.cpp window_places.h
    QML_FILES
        qml/AgendaContent.qml
        qml/AppEntryIcon.qml
        qml/BackgroundPage.qml
        qml/BackgroundWindow.qml
        qml/Badge.qml
        qml/BarButton.qml
        qml/BarContent.qml
        qml/BarWindow.qml
        qml/BluetoothPage.qml
        qml/CalendarContent.qml
        qml/CalendarWindow.qml
        qml/ClockContent.qml
        qml/DesktopIcon.qml
        qml/DesktopIcons.qml
        qml/DiscQuestion.qml
        qml/DisplayQuestion.qml
        qml/DockContent.qml
        qml/DockItem.qml
        qml/DockWindow.qml
        qml/FileAskQuestion.qml
        qml/FileCaseQuestion.qml
        qml/FileFactsQuestion.qml
        qml/FileOpenQuestion.qml
        qml/FileWorks.qml
        qml/LauncherContent.qml
        qml/LauncherFile.qml
        qml/LauncherItem.qml
        qml/LauncherWindow.qml
        qml/LayoutsContent.qml
        qml/LayoutsWindow.qml
        qml/Levels.qml
        qml/LockContent.qml
        qml/Main.qml
        qml/MediaContent.qml
        qml/MediaOpener.qml
        qml/MediaTile.qml
        qml/MenuLists.qml
        qml/MenuWindow.qml
        qml/MessageWindow.qml
        qml/MeterContent.qml
        qml/MeterWindow.qml
        qml/MonthView.qml
        qml/NoticeCard.qml
        qml/NoticeCards.qml
        qml/NoticesWindow.qml
        qml/OfferContent.qml
        qml/OfferWindow.qml
        qml/OverlayWindow.qml
        qml/OverviewCell.qml
        qml/OverviewContent.qml
        qml/OverviewDesktop.qml
        qml/OverviewDrag.qml
        qml/OverviewWindow.qml
        qml/PageButton.qml
        qml/Pager.qml
        qml/PairingQuestion.qml
        qml/PanelPlace.qml
        qml/PanelWindow.qml
        qml/PasswordQuestion.qml
        qml/PerformanceContent.qml
        qml/PermissionQuestion.qml
        qml/PowerQuestion.qml
        qml/PreviewWindow.qml
        qml/ProgramIcon.qml
        qml/Question.qml
        qml/QuestionContent.qml
        qml/QuestionWindow.qml
        qml/QuickContent.qml
        qml/QuickPage.qml
        qml/QuickRow.qml
        qml/QuickSection.qml
        qml/QuickTile.qml
        qml/QuickWindow.qml
        qml/Rehearsal.qml
        qml/RoundButton.qml
        qml/RoundRow.qml
        qml/RoundSymbol.qml
        qml/ScreenSurfaces.qml
        qml/ShieldWindow.qml
        qml/SoundPage.qml
        qml/StateButton.qml
        qml/WallpaperCopies.qml
        qml/WallpaperRotation.qml
        qml/WelcomeButton.qml
        qml/WelcomeChoice.qml
        qml/WelcomeColors.qml
        qml/WelcomeComfort.qml
        qml/WelcomeContent.qml
        qml/WelcomeFace.qml
        qml/WelcomeHero.qml
        qml/WelcomeMark.qml
        qml/WelcomeMove.qml
        qml/WelcomeMoves.qml
        qml/WelcomeNetwork.qml
        qml/WelcomePage.qml
        qml/WelcomeRise.qml
        qml/WelcomeSea.qml
        qml/WelcomeSounds.qml
        qml/WelcomeStyles.qml
        qml/WelcomeTide.qml
        qml/WelcomeWallpapers.qml
        qml/WelcomeWindow.qml
        qml/WidgetTools.qml
        qml/WidgetsContent.qml
        qml/WidgetsWindow.qml
        qml/WifiPage.qml
        qml/WindowReturn.qml
        qml/WorkWindow.qml
        ${rules}
)
qt_add_shaders(orla_shell_ui orla_shell_ui_shaders PREFIX /qt/qml/Orla/Shell FILES shaders/sea.frag)
target_include_directories(orla_shell_ui
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}
    PRIVATE ${PROJECT_SOURCE_DIR}/src/session # Only the exit codes.
)
target_link_libraries(orla_shell_ui
    PUBLIC orla_calendar orla_compositor orla_files orla_launcher orla_notices orla_services orla_settings orla_shortcuts Qt6::DBus Qt6::Quick
    PRIVATE KF6::GlobalAccel KF6::IdleTime KF6::ScreenDpms KF6::WindowSystem orla_icon_provider orla_surfaces
)
add_dependencies(orla_shell_ui orla_ui orla_calendarplugin orla_filesplugin orla_noticesplugin orla_servicesplugin orla_settingsplugin)

# What the menu "Ajuda" opens, with programs of the person: they need real files.
set(help
    ${PROJECT_SOURCE_DIR}/resources/help/guide.html
    ${PROJECT_SOURCE_DIR}/qml/Orla/fonts/Onest.ttf
    ${PROJECT_SOURCE_DIR}/design/img/orla-d.jpg
    ${PROJECT_SOURCE_DIR}/design/img/orla-l.jpg
)
file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/share/orla/help)
foreach(path IN LISTS help)
    cmake_path(GET path FILENAME name)
    file(CREATE_LINK ${path} ${CMAKE_BINARY_DIR}/share/orla/help/${name} SYMBOLIC)
endforeach()
install(FILES ${help} DESTINATION share/orla/help)

qt_add_executable(orla_shell main.cpp)
orla_program(orla_shell orla-shell)
add_dependencies(orla_shell orla_clipboard)
target_link_libraries(orla_shell PRIVATE orla_icon_provider orla_session_parts orla_shell_uiplugin orla_surfacesplugin orla_shell_ui)
install(FILES ${PROJECT_SOURCE_DIR}/resources/programs/orla-shell.desktop DESTINATION share/applications)
