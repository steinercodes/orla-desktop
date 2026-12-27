qt_add_executable(tst_app_identity tst_app_identity.cpp)
target_link_libraries(tst_app_identity PRIVATE window_list_core Qt6::Test)
add_test(NAME app_identity COMMAND tst_app_identity)

qt_add_executable(tst_window_list_model tst_window_list_model.cpp)
target_link_libraries(tst_window_list_model PRIVATE window_list_core Qt6::Test)
add_test(NAME window_list_model COMMAND tst_window_list_model)

set_tests_properties(app_identity window_list_model PROPERTIES TIMEOUT 60)

# Runs the real binary. The socket name does not exist, so a broken guard cannot reach the host.
add_test(NAME refuses_foreign_session COMMAND orla-window-list)
set_tests_properties(refuses_foreign_session PROPERTIES
    ENVIRONMENT "WAYLAND_DISPLAY=foreign-session-that-does-not-exist"
    PASS_REGULAR_EXPRESSION "refusing to start: WAYLAND_DISPLAY 'foreign-session-that-does-not-exist'"
    TIMEOUT 10
)
