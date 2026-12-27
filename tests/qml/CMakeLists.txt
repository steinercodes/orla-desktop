qt_add_executable(tst_qml tst_qml.cpp)
target_compile_definitions(tst_qml PRIVATE ORLA_VISUAL_DIR="${PROJECT_SOURCE_DIR}/tests/visual")
target_link_libraries(tst_qml PRIVATE Qt6::Quick Qt6::QuickTest)
add_dependencies(tst_qml orla_ui)
foreach(name IN ITEMS controls fields icons label)
    add_test(NAME qml_${name} COMMAND tst_qml -input ${CMAKE_CURRENT_SOURCE_DIR}/tst_${name}.qml)
    set_tests_properties(qml_${name} PROPERTIES
        ENVIRONMENT "${test_environment};LC_ALL=pt_BR.UTF-8;LANGUAGE=pt_BR" TIMEOUT 120)
endforeach()

# Changes the stored preferences and notices, and looks at the trash: in a private bus and in a home that lasts as long as
# the test.
file(GENERATE OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/follower.sh CONTENT [[
#!/bin/bash
set -eu
folder=$(mktemp -d)
export HOME=$folder/home XDG_CACHE_HOME=$folder/cache XDG_CONFIG_HOME=$folder/config XDG_DATA_HOME=$folder/data XDG_STATE_HOME=$folder/state
trap 'rm -rf -- "$folder"' EXIT
mkdir -- "$HOME" "$XDG_CACHE_HOME" "$XDG_CONFIG_HOME" "$XDG_DATA_HOME" "$XDG_STATE_HOME"
"$@"
]])
add_test(NAME qml_follower
    COMMAND ${DBUS_RUN_SESSION} --config-file=${PROJECT_SOURCE_DIR}/tools/nested-session-bus.conf
        -- bash ${CMAKE_CURRENT_BINARY_DIR}/follower.sh
        $<TARGET_FILE:tst_qml> -input ${CMAKE_CURRENT_SOURCE_DIR}/tst_follower.qml
)
set_tests_properties(qml_follower PROPERTIES ENVIRONMENT "${test_environment}" TIMEOUT 60)
add_dependencies(tst_qml orla_settingsplugin)

# The lock screen, from the files of its package.
foreach(name IN ITEMS lock_scene lock_session)
    add_test(NAME qml_${name}
        COMMAND ${DBUS_RUN_SESSION} --config-file=${PROJECT_SOURCE_DIR}/tools/nested-session-bus.conf
            -- $<TARGET_FILE:tst_qml> -input ${CMAKE_CURRENT_SOURCE_DIR}/tst_${name}.qml
    )
    set_tests_properties(qml_${name} PROPERTIES
        ENVIRONMENT "${test_environment};QT_QUICK_BACKEND=software;LC_ALL=pt_BR.UTF-8;LANGUAGE=pt_BR" TIMEOUT 180)
endforeach()
add_dependencies(tst_qml orla_lock)

# The parts of the shell, which are in a library of their own.
qt_add_executable(tst_shell_qml notice_samples.h shell_samples.h tst_qml.cpp)
target_compile_definitions(tst_shell_qml PRIVATE ORLA_SHELL_SAMPLES ORLA_VISUAL_DIR="${PROJECT_SOURCE_DIR}/tests/visual")
target_link_libraries(tst_shell_qml PRIVATE
    orla_shell_ui orla_shell_uiplugin orla_surfaces orla_surfacesplugin Qt6::Quick Qt6::QuickTest)
foreach(name IN ITEMS notices overview shell)
    add_test(NAME qml_${name}
        COMMAND ${DBUS_RUN_SESSION} --config-file=${PROJECT_SOURCE_DIR}/tools/nested-session-bus.conf
            -- bash ${CMAKE_CURRENT_BINARY_DIR}/follower.sh
            $<TARGET_FILE:tst_shell_qml> -input ${CMAKE_CURRENT_SOURCE_DIR}/tst_${name}.qml
    )
    set_tests_properties(qml_${name} PROPERTIES
        ENVIRONMENT "${test_environment};LC_ALL=pt_BR.UTF-8;LANGUAGE=pt_BR" TIMEOUT 120)
endforeach()

# Those that show the services of the system, with services of the test.
qt_add_executable(tst_quick_qml service_samples.h ../services/simulated_services.h tst_qml.cpp)
target_include_directories(tst_quick_qml PRIVATE ../services)
target_compile_definitions(tst_quick_qml PRIVATE
    ORLA_PROGRAM_PICTURES
    ORLA_SERVICE_SAMPLES
    ORLA_BACKGROUND_PROGRAM="${PROJECT_SOURCE_DIR}/tests/support/background_program.py"
    ORLA_FAKE_PLAYER="${PROJECT_SOURCE_DIR}/tests/support/fake_player.py"
    ORLA_SIMULATED_SERVICES="${PROJECT_SOURCE_DIR}/tests/support/simulated_services.py"
    ORLA_VISUAL_DIR="${PROJECT_SOURCE_DIR}/tests/visual"
)
target_link_libraries(tst_quick_qml PRIVATE orla_shell_ui orla_shell_uiplugin Qt6::Quick Qt6::QuickTest)
add_test(NAME qml_quick
    COMMAND ${DBUS_RUN_SESSION} --config-file=${PROJECT_SOURCE_DIR}/tools/nested-session-bus.conf
        -- bash ${CMAKE_CURRENT_BINARY_DIR}/follower.sh
        $<TARGET_FILE:tst_quick_qml> -input ${CMAKE_CURRENT_SOURCE_DIR}/tst_quick.qml
)
set_tests_properties(qml_quick PROPERTIES ENVIRONMENT "${test_environment};LC_ALL=pt_BR.UTF-8;LANGUAGE=pt_BR" TIMEOUT 120)

# The settings application, in the same way.
qt_add_executable(tst_settings_qml
    service_samples.h settings_samples.h ../services/simulated_services.h ../unit/other_shell.h tst_qml.cpp)
target_include_directories(tst_settings_qml PRIVATE ../services ../unit)
target_compile_definitions(tst_settings_qml PRIVATE
    ORLA_SERVICE_SAMPLES
    ORLA_FAKE_PASSWD="$<TARGET_FILE:fake_passwd>"
    ORLA_SETTINGS_SAMPLES
    ORLA_BACKGROUND_PROGRAM="${PROJECT_SOURCE_DIR}/tests/support/background_program.py"
    ORLA_FAKE_PLAYER="${PROJECT_SOURCE_DIR}/tests/support/fake_player.py"
    ORLA_SIMULATED_SERVICES="${PROJECT_SOURCE_DIR}/tests/support/simulated_services.py"
    ORLA_VISUAL_DIR="${PROJECT_SOURCE_DIR}/tests/visual"
)
target_link_libraries(tst_settings_qml PRIVATE
    orla_app orla_appplugin orla_icon_provider orla_settings_ui orla_settings_uiplugin orla_surfaces orla_surfacesplugin
    Qt6::DBus Qt6::Quick Qt6::QuickTest)
add_dependencies(tst_settings_qml fake_passwd)
add_test(NAME qml_settings
    COMMAND ${DBUS_RUN_SESSION} --config-file=${PROJECT_SOURCE_DIR}/tools/nested-session-bus.conf
        -- bash ${CMAKE_CURRENT_BINARY_DIR}/follower.sh
        $<TARGET_FILE:tst_settings_qml> -input ${CMAKE_CURRENT_SOURCE_DIR}/tst_settings.qml
)
set_tests_properties(qml_settings PROPERTIES ENVIRONMENT "${test_environment};LC_ALL=pt_BR.UTF-8;LANGUAGE=pt_BR" TIMEOUT 180)

# What the portals ask.
qt_add_executable(tst_portal_qml portal_samples.h tst_qml.cpp)
target_compile_definitions(tst_portal_qml PRIVATE ORLA_PORTAL_SAMPLES ORLA_VISUAL_DIR="${PROJECT_SOURCE_DIR}/tests/visual")
target_link_libraries(tst_portal_qml PRIVATE
    orla_portal_parts orla_portal_partsplugin orla_surfaces orla_surfacesplugin Qt6::Quick Qt6::QuickTest)
add_test(NAME qml_portal
    COMMAND ${DBUS_RUN_SESSION} --config-file=${PROJECT_SOURCE_DIR}/tools/nested-session-bus.conf
        -- bash ${CMAKE_CURRENT_BINARY_DIR}/follower.sh
        $<TARGET_FILE:tst_portal_qml> -input ${CMAKE_CURRENT_SOURCE_DIR}/tst_portal.qml
)
set_tests_properties(qml_portal PROPERTIES ENVIRONMENT "${test_environment};LC_ALL=pt_BR.UTF-8;LANGUAGE=pt_BR" TIMEOUT 120)
