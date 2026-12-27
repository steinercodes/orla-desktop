# The login screen (spec 0024), always with an invented greetd: no account of this computer is asked for anything.
qt_add_executable(tst_login tst_login.cpp)
target_link_libraries(tst_login PRIVATE orla_login_parts Qt6::Test)
add_test(NAME login COMMAND tst_login)
set_tests_properties(login PROPERTIES ENVIRONMENT "${test_environment}" TIMEOUT 60)

# One test for each case, as in tests/shell.
set(program ${CMAKE_CURRENT_SOURCE_DIR}/test_login.py)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${program})
file(STRINGS ${program} cases REGEX "^    def test_")
foreach(line IN LISTS cases)
    string(REGEX REPLACE "^    def test_([a-z0-9_]+).*" "\\1" name "${line}")
    add_test(NAME login_${name} COMMAND Python3::Interpreter ${program} LoginTest.test_${name})
    set_tests_properties(login_${name} PROPERTIES LABELS session TIMEOUT 180
        ENVIRONMENT "ORLA_BUILD_DIR=${CMAKE_BINARY_DIR};ASAN_OPTIONS=detect_leaks=0")
endforeach()
