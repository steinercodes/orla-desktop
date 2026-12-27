# The adapters of the services, each one with a real or a simulated service of its own.
foreach(name IN ITEMS accounts airplane background bluetooth brightness countdown discs displays hotspot keep_awake load lock media network
    night_light notices own_notices permissions portal_permissions power sound storage)
    qt_add_executable(tst_${name} tst_${name}.cpp)
    target_compile_definitions(tst_${name} PRIVATE
        ORLA_BACKGROUND_PROGRAM="${PROJECT_SOURCE_DIR}/tests/support/background_program.py"
        ORLA_FAKE_PLAYER="${PROJECT_SOURCE_DIR}/tests/support/fake_player.py"
        ORLA_FAKE_SYSTEM="${PROJECT_SOURCE_DIR}/tests/support/fake_system.py"
        ORLA_SIMULATED_SERVICES="${PROJECT_SOURCE_DIR}/tests/support/simulated_services.py"
    )
    target_link_libraries(tst_${name} PRIVATE orla_services Qt6::Test)
    add_test(NAME ${name}
        COMMAND ${DBUS_RUN_SESSION} --config-file=${PROJECT_SOURCE_DIR}/tools/nested-session-bus.conf
            -- $<TARGET_FILE:tst_${name}>
    )
    set_tests_properties(${name} PROPERTIES ENVIRONMENT "${test_environment}" TIMEOUT 90)
endforeach()
target_sources(tst_sound PRIVATE simulated_services.h)

# In the place of the program that changes a password: no test ever talks to the one of the system.
pkg_check_modules(pam_misc REQUIRED IMPORTED_TARGET pam_misc)
qt_add_executable(fake_passwd ${PROJECT_SOURCE_DIR}/tests/support/fake_passwd.cpp)
target_link_libraries(fake_passwd PRIVATE PkgConfig::pam_misc)
target_compile_definitions(tst_accounts PRIVATE ORLA_FAKE_PASSWD="$<TARGET_FILE:fake_passwd>")
target_link_libraries(tst_accounts PRIVATE PkgConfig::crypt)
add_dependencies(tst_accounts fake_passwd)

# Instead of the conversation about the password that polkit has with PAM. Without it, this test would reach the accounts
# of this computer, and fake_permissions.py refuses to ask.
pkg_check_modules(polkit_agent REQUIRED IMPORTED_TARGET polkit-agent-1)
add_library(fake_conversation SHARED ${PROJECT_SOURCE_DIR}/tests/support/fake_conversation.cpp)
target_link_libraries(fake_conversation PRIVATE PkgConfig::polkit_agent)
# Before the library whose place it takes, although no symbol of the program itself asks for it.
target_link_options(tst_permissions BEFORE PRIVATE
    "LINKER:--push-state,--no-as-needed" "$<TARGET_LINKER_FILE:fake_conversation>" "LINKER:--pop-state")
target_link_options(tst_permissions PRIVATE "LINKER:-rpath,$<TARGET_FILE_DIR:fake_conversation>")
add_dependencies(tst_permissions fake_conversation)

add_test(NAME sound_filter COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/test_sound_filter.py)
set_tests_properties(sound_filter PROPERTIES
    ENVIRONMENT "ORLA_BUILD_DIR=${CMAKE_BINARY_DIR};PYTHONDONTWRITEBYTECODE=1" TIMEOUT 90)

configure_file(woken.service.in woken/org.freedesktop.UDisks2.service @ONLY)
configure_file(woken-bus.conf.in woken-bus.conf @ONLY)
qt_add_executable(tst_woken tst_woken.cpp)
target_link_libraries(tst_woken PRIVATE orla_services Qt6::Test)
add_test(NAME woken COMMAND ${DBUS_RUN_SESSION} --config-file=${CMAKE_CURRENT_BINARY_DIR}/woken-bus.conf -- $<TARGET_FILE:tst_woken>)
set_tests_properties(woken PROPERTIES ENVIRONMENT "${test_environment}" TIMEOUT 30)

# The shell looks for the program next to its own folder.
configure_file(told_filter.sh filter/lib/orla/orla-sound-filter COPYONLY)
qt_add_executable(tst_filter_program tst_filter_program.cpp)
set_target_properties(tst_filter_program PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/filter/bin)
target_link_libraries(tst_filter_program PRIVATE orla_services Qt6::Test)
add_test(NAME filter_program COMMAND tst_filter_program)
set_tests_properties(filter_program PROPERTIES ENVIRONMENT "${test_environment}" TIMEOUT 30)
