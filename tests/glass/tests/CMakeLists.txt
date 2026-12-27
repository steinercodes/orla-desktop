qt_add_executable(tst_rounded_region tst_rounded_region.cpp)
target_link_libraries(tst_rounded_region PRIVATE glass_ui Qt6::Test)
add_test(NAME rounded_region COMMAND tst_rounded_region)

qt_add_executable(tst_glass_rule tst_glass_rule.cpp)
target_compile_definitions(tst_glass_rule PRIVATE ORLA_QML_DIR="${repository_dir}/qml")
target_link_libraries(tst_glass_rule PRIVATE Qt6::Quick Qt6::Test)
add_test(NAME glass_rule COMMAND tst_glass_rule)

set_tests_properties(rounded_region glass_rule PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software"
    TIMEOUT 60
)

# Runs the real binary. The socket name does not exist, so a broken guard cannot reach the host.
add_test(NAME refuses_foreign_session COMMAND orla-glass)
set_tests_properties(refuses_foreign_session PROPERTIES
    ENVIRONMENT "WAYLAND_DISPLAY=foreign-session-that-does-not-exist"
    PASS_REGULAR_EXPRESSION "refusing to start: WAYLAND_DISPLAY 'foreign-session-that-does-not-exist'"
    TIMEOUT 10
)
