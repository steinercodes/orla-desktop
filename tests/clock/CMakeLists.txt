# The clock (spec 0031).
foreach(name IN ITEMS world_clock)
    qt_add_executable(tst_${name} tst_${name}.cpp)
    target_link_libraries(tst_${name} PRIVATE orla_clock_ui Qt6::Test)
    add_test(NAME ${name}
        COMMAND ${DBUS_RUN_SESSION} --config-file=${PROJECT_SOURCE_DIR}/tools/nested-session-bus.conf
            -- $<TARGET_FILE:tst_${name}>
    )
    set_tests_properties(${name} PROPERTIES ENVIRONMENT "${test_environment};LANGUAGE=C" TIMEOUT 60)
endforeach()

# The window, with preferences that are only of this test.
set(qml_tests ${PROJECT_SOURCE_DIR}/tests/qml)
qt_add_executable(tst_clock_qml ${qml_tests}/tst_qml.cpp)
target_compile_definitions(tst_clock_qml PRIVATE
    ORLA_APP_MEASURES="reference/clock.json" ORLA_VISUAL_DIR="${PROJECT_SOURCE_DIR}/tests/visual")
target_link_libraries(tst_clock_qml PRIVATE
    orla_app orla_appplugin orla_clock_ui orla_clock_uiplugin orla_surfaces orla_surfacesplugin
    Qt6::Quick Qt6::QuickTest)
add_test(NAME qml_clock_app
    COMMAND ${DBUS_RUN_SESSION} --config-file=${PROJECT_SOURCE_DIR}/tools/nested-session-bus.conf
        -- bash $<TARGET_PROPERTY:tst_qml,BINARY_DIR>/follower.sh
        $<TARGET_FILE:tst_clock_qml> -input ${CMAKE_CURRENT_SOURCE_DIR}/tst_clock_app.qml
)
set_tests_properties(qml_clock_app PROPERTIES
    ENVIRONMENT "${test_environment};LC_ALL=pt_BR.UTF-8;LANGUAGE=pt_BR" TIMEOUT 120)
