qt_add_executable(tst_shell_layout tst_shell_layout.cpp)
target_link_libraries(tst_shell_layout PRIVATE layer_surfaces_ui Qt6::Test)
add_test(NAME shell_layout COMMAND tst_shell_layout)

qt_add_executable(tst_input_region tst_input_region.cpp)
target_link_libraries(tst_input_region PRIVATE layer_surfaces_ui Qt6::Test)
add_test(NAME input_region COMMAND tst_input_region)

set_tests_properties(shell_layout input_region PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software"
    TIMEOUT 60
)

# Runs the real binary. The socket name does not exist, so a broken guard cannot reach the host.
add_test(NAME refuses_foreign_session COMMAND orla-layer-surfaces)
set_tests_properties(refuses_foreign_session PROPERTIES
    ENVIRONMENT "WAYLAND_DISPLAY=foreign-session-that-does-not-exist"
    PASS_REGULAR_EXPRESSION "refusing to start: WAYLAND_DISPLAY 'foreign-session-that-does-not-exist'"
    TIMEOUT 10
)
