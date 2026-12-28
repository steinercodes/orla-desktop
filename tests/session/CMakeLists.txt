# The session around the shell, from the login to the end (spec 0021). Orla is installed in a directory of the build, and
# the tests show it to their programs as a part of /usr.
set(stage ${CMAKE_CURRENT_BINARY_DIR}/stage)
add_test(NAME install COMMAND ${CMAKE_COMMAND} -DBUILD=${CMAKE_BINARY_DIR} -DSTAGE=${stage}
    -P ${CMAKE_CURRENT_SOURCE_DIR}/install.cmake)
set_tests_properties(install PROPERTIES FIXTURES_SETUP installed TIMEOUT 60)

function(orla_session_test name)
    add_test(NAME session_${name} COMMAND ${Python3_EXECUTABLE} -W ignore ${CMAKE_CURRENT_SOURCE_DIR}/test_installed.py ${ARGN})
    set_tests_properties(session_${name} PROPERTIES
        ENVIRONMENT "ORLA_BUILD_DIR=${CMAKE_BINARY_DIR}"
        FIXTURES_REQUIRED installed
        LABELS session
        TIMEOUT 180
    )
endfunction()
orla_session_test(files FilesTest)
# KWin cannot load what the sanitizers changed, and here it finds Orla as a person would.
if(NOT ORLA_SANITIZE)
    foreach(name IN ITEMS opens frame_follows_the_person list_of_applications lock_screen login environment compositor_fails portals other_programs shell_hangs
        nothing_to_lock_with older_than_the_compositor inside_another_session)
        orla_session_test(${name} InstalledTest.test_${name})
    endforeach()
endif()
