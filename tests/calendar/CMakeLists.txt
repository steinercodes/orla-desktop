# The calendar and what the session knows of it (spec 0032).
foreach(name IN ITEMS agenda day_text event_file events reminders)
    qt_add_executable(tst_${name} tst_${name}.cpp)
    target_link_libraries(tst_${name} PRIVATE orla_calendar orla_services orla_settings Qt6::DBus Qt6::Gui Qt6::Test)
    add_test(NAME ${name}
        COMMAND ${DBUS_RUN_SESSION} --config-file=${PROJECT_SOURCE_DIR}/tools/nested-session-bus.conf
            -- $<TARGET_FILE:tst_${name}>
    )
    set_tests_properties(${name} PROPERTIES ENVIRONMENT "${test_environment};LANGUAGE=C" TIMEOUT 60)
endforeach()

# The window, with preferences and events that are only of this test.
set(qml_tests ${PROJECT_SOURCE_DIR}/tests/qml)
qt_add_executable(tst_calendar_qml ${qml_tests}/tst_qml.cpp calendar_samples.h)
target_include_directories(tst_calendar_qml PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_definitions(tst_calendar_qml PRIVATE
    ORLA_APP_MEASURES="reference/calendar.json" ORLA_CALENDAR_SAMPLES ORLA_VISUAL_DIR="${PROJECT_SOURCE_DIR}/tests/visual")
target_link_libraries(tst_calendar_qml PRIVATE
    orla_app orla_appplugin orla_calendar_ui orla_calendar_uiplugin orla_surfaces orla_surfacesplugin
    Qt6::Quick Qt6::QuickTest)
add_test(NAME qml_calendar_app
    COMMAND ${DBUS_RUN_SESSION} --config-file=${PROJECT_SOURCE_DIR}/tools/nested-session-bus.conf
        -- bash $<TARGET_PROPERTY:tst_qml,BINARY_DIR>/follower.sh
        $<TARGET_FILE:tst_calendar_qml> -input ${CMAKE_CURRENT_SOURCE_DIR}/tst_calendar_app.qml
)
set_tests_properties(qml_calendar_app PROPERTIES
    ENVIRONMENT "${test_environment};LC_ALL=pt_BR.UTF-8;LANGUAGE=pt_BR" TIMEOUT 120)
