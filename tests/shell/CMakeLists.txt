# A program of the test, as real ones with only an icon are.
find_package(Qt6 6.11 REQUIRED COMPONENTS Widgets)
qt_add_executable(orla-tray-program ${PROJECT_SOURCE_DIR}/tests/support/tray_program.cpp)
target_link_libraries(orla-tray-program PRIVATE Qt6::Widgets)
qt_add_executable(orla-edge-program ${PROJECT_SOURCE_DIR}/tests/support/edge_program.cpp)
target_link_libraries(orla-edge-program PRIVATE Qt6::Quick orla_surfaces orla_surfacesplugin)

# One test for each case, because each has its own session and they can run at the same time. The names come from the
# programs themselves, so that a new case is never forgotten.
foreach(subject IN ITEMS accounts applications background calculator calendar clipboard clock connections desktop discs displays failures files frame gallery keyboard kinds layout lock menus
    monitors notes notices notices_app overview overview_effect permissions player power preferences quick session settings shortcuts welcome widgets windows)
    set(program ${CMAKE_CURRENT_SOURCE_DIR}/test_${subject}.py)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${program})
    file(STRINGS ${program} class REGEX "^class [A-Za-z]+Test\\(")
    string(REGEX REPLACE "^class ([A-Za-z]+)\\(.*" "\\1" class "${class}")
    file(STRINGS ${program} cases REGEX "^    def test_")
    foreach(line IN LISTS cases)
        string(REGEX REPLACE "^    def test_([a-z0-9_]+).*" "\\1" name "${line}")
        add_test(NAME shell_${subject}_${name}
            COMMAND Python3::Interpreter ${program} ${class}.test_${name})
        set_tests_properties(shell_${subject}_${name} PROPERTIES LABELS session TIMEOUT 300
            # Without the search for leaks: it finds those of the graphics driver, and changes the exit code of the shell.
            ENVIRONMENT "ORLA_BUILD_DIR=${CMAKE_BINARY_DIR};ASAN_OPTIONS=detect_leaks=0;${test_decoder}")
    endforeach()
endforeach()
