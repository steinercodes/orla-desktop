# What an application sees of the portals (specs 0009 and 0023), with the program of the product and the installed
# services in a nested session. One test for each case, as in tests/shell. test_firefox.py is only for a person to run: it
# needs that program.

# The window that the tests share.
function(add_test_window)
    set(BUILD_TESTING OFF)
    add_subdirectory(${PROJECT_SOURCE_DIR}/tests/nested-client ${CMAKE_BINARY_DIR}/tests/nested-client)
endfunction()
add_test_window()

foreach(subject IN ITEMS appearance awake consent files isolation notices open_with permissions services settings
    sharing)
    set(program ${CMAKE_CURRENT_SOURCE_DIR}/integration/test_${subject}.py)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${program})
    file(STRINGS ${program} lines REGEX "^class [A-Za-z]+Tests?[(:]|^    def test_")
    foreach(line IN LISTS lines)
        if(line MATCHES "^class FileTests")
            set(class OrlaFilesTest) # Of the ones that it has, the one that answers in a session of Orla.
        elseif(line MATCHES "^class ([A-Za-z]+)")
            set(class ${CMAKE_MATCH_1})
        elseif(line MATCHES "^    def test_([a-z0-9_]+)")
            set(name portal_${subject}_${CMAKE_MATCH_1})
            add_test(NAME ${name} COMMAND Python3::Interpreter -W ignore ${program} ${class}.test_${CMAKE_MATCH_1})
            set_tests_properties(${name} PROPERTIES LABELS session TIMEOUT 300
                ENVIRONMENT "ORLA_BUILD_DIR=${CMAKE_BINARY_DIR};ASAN_OPTIONS=detect_leaks=0")
        endif()
    endforeach()
endforeach()

# Its logic, with an invented compositor and invented services.
foreach(name IN ITEMS choices consent_queue file_chooser portal_notices portal_settings screenshot_file)
    qt_add_executable(tst_${name} unit/tst_${name}.cpp)
    target_include_directories(tst_${name} PRIVATE ${PROJECT_SOURCE_DIR}/tests/unit)
    target_link_libraries(tst_${name} PRIVATE orla_portal_parts Qt6::Test)
    add_test(NAME ${name}
        COMMAND ${DBUS_RUN_SESSION} --config-file=${PROJECT_SOURCE_DIR}/tools/nested-session-bus.conf -- $<TARGET_FILE:tst_${name}>)
    set_tests_properties(${name} PROPERTIES ENVIRONMENT "${test_environment};LANGUAGE=C" TIMEOUT 60)
endforeach()
