qt_add_executable(tst_output_model tst_output_model.cpp)
target_link_libraries(tst_output_model PRIVATE monitors_ui Qt6::Test)
add_test(NAME output_model COMMAND tst_output_model)

qt_add_executable(tst_primary_output tst_primary_output.cpp)
target_link_libraries(tst_primary_output PRIVATE primary_output Qt6::Test)
add_test(NAME primary_output COMMAND tst_primary_output)

set_tests_properties(output_model primary_output PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 60)

# Runs the real binary. The socket name does not exist, so a broken guard cannot reach the host.
add_test(NAME refuses_foreign_session COMMAND orla-monitors)
set_tests_properties(refuses_foreign_session PROPERTIES
    ENVIRONMENT "WAYLAND_DISPLAY=foreign-session-that-does-not-exist"
    PASS_REGULAR_EXPRESSION "refusing to start: WAYLAND_DISPLAY 'foreign-session-that-does-not-exist'"
    TIMEOUT 10
)
