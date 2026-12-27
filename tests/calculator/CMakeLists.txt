# The calculator (spec 0030).
foreach(name IN ITEMS expression calculator)
    qt_add_executable(tst_${name} tst_${name}.cpp)
    target_link_libraries(tst_${name} PRIVATE orla_calculator_ui Qt6::Test)
    add_test(NAME ${name} COMMAND tst_${name})
    set_tests_properties(${name} PROPERTIES ENVIRONMENT "${test_environment};LANGUAGE=C" TIMEOUT 60)
endforeach()

# The window, with preferences that are only of this test.
set(qml_tests ${PROJECT_SOURCE_DIR}/tests/qml)
qt_add_executable(tst_calculator_qml ${qml_tests}/tst_qml.cpp)
target_compile_definitions(tst_calculator_qml PRIVATE
    ORLA_APP_MEASURES="reference/calculator.json" ORLA_VISUAL_DIR="${PROJECT_SOURCE_DIR}/tests/visual")
target_link_libraries(tst_calculator_qml PRIVATE
    orla_app orla_appplugin orla_calculator_ui orla_calculator_uiplugin orla_surfaces orla_surfacesplugin
    Qt6::Quick Qt6::QuickTest)
add_test(NAME qml_calculator_app
    COMMAND ${DBUS_RUN_SESSION} --config-file=${PROJECT_SOURCE_DIR}/tools/nested-session-bus.conf
        -- bash $<TARGET_PROPERTY:tst_qml,BINARY_DIR>/follower.sh
        $<TARGET_FILE:tst_calculator_qml> -input ${CMAKE_CURRENT_SOURCE_DIR}/tst_calculator_app.qml
)
set_tests_properties(qml_calculator_app PROPERTIES
    ENVIRONMENT "${test_environment};LC_ALL=pt_BR.UTF-8;LANGUAGE=pt_BR" TIMEOUT 120)
