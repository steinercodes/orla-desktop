qt_add_executable(tst_nested_session_guard tst_nested_session_guard.cpp)
target_link_libraries(tst_nested_session_guard PRIVATE nested_session_guard Qt6::Test)
add_test(NAME nested_session_guard COMMAND tst_nested_session_guard)

qt_add_executable(tst_main_window tst_main_window.cpp)
target_link_libraries(tst_main_window PRIVATE nested_client_uiplugin Qt6::Quick Qt6::QuickTest)
add_test(NAME main_window
    COMMAND tst_main_window -input ${CMAKE_CURRENT_SOURCE_DIR}/tst_main_window.qml)

set_tests_properties(nested_session_guard main_window PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software"
    TIMEOUT 60
)

# Runs the real binary. The socket name does not exist, so a broken guard cannot reach the host.
add_test(NAME refuses_foreign_session COMMAND orla-nested-client)
set_tests_properties(refuses_foreign_session PROPERTIES
    ENVIRONMENT "WAYLAND_DISPLAY=foreign-session-that-does-not-exist"
    PASS_REGULAR_EXPRESSION "refusing to start: WAYLAND_DISPLAY 'foreign-session-that-does-not-exist'"
    TIMEOUT 10
)
