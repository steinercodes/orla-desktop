# The notices between the shell and the other programs of Orla, and their application (spec 0028).
set(qml_tests ${PROJECT_SOURCE_DIR}/tests/qml)
qt_add_executable(tst_notice_book tst_notice_book.cpp)
target_link_libraries(tst_notice_book PRIVATE orla_notices orla_services orla_shell_ui Qt6::Test)
add_test(NAME notice_book
    COMMAND ${DBUS_RUN_SESSION} --config-file=${PROJECT_SOURCE_DIR}/tools/nested-session-bus.conf
        -- $<TARGET_FILE:tst_notice_book>
)
set_tests_properties(notice_book PROPERTIES ENVIRONMENT "${test_environment}" TIMEOUT 90)

qt_add_executable(tst_notices_qml notice_shell.h ${qml_tests}/tst_qml.cpp)
target_include_directories(tst_notices_qml PRIVATE .)
target_compile_definitions(tst_notices_qml PRIVATE
    ORLA_NOTICES_SAMPLES ORLA_VISUAL_DIR="${PROJECT_SOURCE_DIR}/tests/visual")
target_link_libraries(tst_notices_qml PRIVATE
    orla_app orla_appplugin orla_icon_provider orla_notices orla_notices_ui orla_notices_uiplugin orla_services orla_shell_ui
    orla_surfaces orla_surfacesplugin Qt6::DBus Qt6::Quick Qt6::QuickTest)
add_test(NAME qml_notices_app
    COMMAND ${DBUS_RUN_SESSION} --config-file=${PROJECT_SOURCE_DIR}/tools/nested-session-bus.conf
        -- bash $<TARGET_PROPERTY:tst_qml,BINARY_DIR>/follower.sh
        $<TARGET_FILE:tst_notices_qml> -input ${CMAKE_CURRENT_SOURCE_DIR}/tst_notices_app.qml
)
set_tests_properties(qml_notices_app PROPERTIES
    ENVIRONMENT "${test_environment};LC_ALL=pt_BR.UTF-8;LANGUAGE=pt_BR" TIMEOUT 180)
