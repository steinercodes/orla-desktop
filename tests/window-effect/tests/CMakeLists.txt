qt_add_executable(tst_shortcut_claim tst_shortcut_claim.cpp)
target_link_libraries(tst_shortcut_claim PRIVATE shortcut_claim Qt6::Test)
add_test(NAME shortcut_claim COMMAND tst_shortcut_claim)

qt_add_executable(tst_client_area tst_client_area.cpp)
target_link_libraries(tst_client_area PRIVATE client_area Qt6::Test)
add_test(NAME client_area COMMAND tst_client_area)

set_tests_properties(shortcut_claim client_area PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 60)

# Runs the real binary. The socket name does not exist, so a broken guard cannot reach the host.
add_test(NAME refuses_foreign_session COMMAND orla-shortcut Meta+K)
set_tests_properties(refuses_foreign_session PROPERTIES
    ENVIRONMENT "WAYLAND_DISPLAY=foreign-session-that-does-not-exist"
    PASS_REGULAR_EXPRESSION "refusing to start: WAYLAND_DISPLAY 'foreign-session-that-does-not-exist'"
    TIMEOUT 10
)
