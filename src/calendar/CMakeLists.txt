# The days, the holidays and the events of the person (spec 0032), for the shell and for the calendar.
pkg_check_modules(LIBICAL REQUIRED IMPORTED_TARGET libical>=3.0)

qt_add_library(orla_calendar SHARED)
qt_add_qml_module(orla_calendar
    URI Orla.Calendar
    VERSION 1.0
    DEPENDENCIES QtQml
    IMPORTS Orla.Services Orla.Settings
    IMPORT_PATH ${QT_QML_OUTPUT_DIRECTORY}
    SOURCES
        agenda.cpp agenda.h
        agenda_item.h
        day_text.cpp day_text.h
        event_file.cpp event_file.h
        events.cpp events.h
        holidays.cpp holidays.h
        reminders.cpp reminders.h
)
target_include_directories(orla_calendar PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(orla_calendar
    PUBLIC Qt6::Core Qt6::Qml KF6::CoreAddons orla_settings
    PRIVATE orla_services PkgConfig::LIBICAL
)
add_dependencies(orla_calendar orla_servicesplugin orla_settingsplugin)
orla_shared_module(orla_calendar orla_calendarplugin Orla/Calendar)
