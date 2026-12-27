# Real operations on real files (spec 0025). Nothing outside of /tmp can be written here, so that no mistake of a test
# reaches the files or the trash of a person. /mnt is another disc, with only 3 MB.
find_program(BWRAP bwrap REQUIRED)
set(own_place ${BWRAP} --die-with-parent --ro-bind / / --dev /dev --proc /proc --bind /tmp /tmp --size 3145728 --tmpfs /mnt)

foreach(name IN ITEMS file_choice file_names file_list file_operations file_opening icon_places)
    qt_add_executable(tst_${name} own_home.h tst_${name}.cpp)
    target_link_libraries(tst_${name} PRIVATE orla_files orla_launcher KF6::Service Qt6::Test)
    add_test(NAME ${name}
        COMMAND ${own_place} ${DBUS_RUN_SESSION} --config-file=${PROJECT_SOURCE_DIR}/tools/nested-session-bus.conf
            -- $<TARGET_FILE:tst_${name}>
    )
    set_tests_properties(${name} PROPERTIES ENVIRONMENT "${test_environment};LANGUAGE=C" TIMEOUT 90)
endforeach()

target_link_libraries(tst_icon_places PRIVATE orla_shell_ui)

# The window of the files, with everything in it. Its home has what the prototype has, and nothing of the computer.
file(GENERATE OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/own_home.sh CONTENT [[
#!/bin/bash
set -eu
folder=$(mktemp -d /tmp/orla-files.XXXXXX)
trap 'chmod -R u+w -- "$folder"; rm -rf -- "$folder"' EXIT
export HOME=$folder/home XDG_CACHE_HOME=$folder/cache XDG_CONFIG_HOME=$folder/config XDG_DATA_HOME=$folder/data
export XDG_STATE_HOME=$folder/state XDG_RUNTIME_DIR=$folder/runtime XDG_DATA_DIRS=$folder/system XDG_CURRENT_DESKTOP=OrlaDev
mkdir -m 700 -- "$HOME" "$XDG_CACHE_HOME" "$XDG_CONFIG_HOME" "$XDG_DATA_HOME" "$XDG_STATE_HOME" "$XDG_RUNTIME_DIR" "$XDG_DATA_DIRS"
ln -s /usr/share/mime "$XDG_DATA_DIRS/mime"
python3 "$1" "$HOME" "$XDG_CONFIG_HOME" "$XDG_DATA_HOME"
shift
"$@"
]])
set(qml_tests ${PROJECT_SOURCE_DIR}/tests/qml)
set(support ${PROJECT_SOURCE_DIR}/tests/support)
qt_add_executable(tst_files_qml
    files_samples.h ${qml_tests}/service_samples.h ../services/simulated_services.h ${qml_tests}/tst_qml.cpp)
target_include_directories(tst_files_qml PRIVATE . ../services ${qml_tests})
target_compile_definitions(tst_files_qml PRIVATE
    ORLA_FILES_SAMPLES
    ORLA_SERVICE_SAMPLES
    ORLA_BACKGROUND_PROGRAM="${support}/background_program.py"
    ORLA_FAKE_PLAYER="${support}/fake_player.py"
    ORLA_SIMULATED_SERVICES="${support}/simulated_services.py"
    ORLA_VISUAL_DIR="${PROJECT_SOURCE_DIR}/tests/visual"
)
target_link_libraries(tst_files_qml PRIVATE
    orla_app orla_appplugin orla_files orla_files_ui orla_files_uiplugin orla_icon_provider orla_surfaces orla_surfacesplugin
    Qt6::DBus Qt6::Quick Qt6::QuickTest)
# And the files in the shell.
qt_add_executable(tst_desktop_qml
    files_samples.h ${qml_tests}/notice_samples.h ${qml_tests}/shell_samples.h ${qml_tests}/tst_qml.cpp)
target_include_directories(tst_desktop_qml PRIVATE . ${qml_tests})
target_compile_definitions(tst_desktop_qml PRIVATE
    ORLA_FILES_SAMPLES ORLA_SHELL_SAMPLES ORLA_VISUAL_DIR="${PROJECT_SOURCE_DIR}/tests/visual")
target_link_libraries(tst_desktop_qml PRIVATE
    orla_files orla_icon_provider orla_shell_ui orla_shell_uiplugin orla_surfaces orla_surfacesplugin Qt6::Quick Qt6::QuickTest)
add_test(NAME qml_desktop
    COMMAND ${own_place} ${DBUS_RUN_SESSION} --config-file=${PROJECT_SOURCE_DIR}/tools/nested-session-bus.conf
        -- bash ${CMAKE_CURRENT_BINARY_DIR}/own_home.sh ${support}/file_samples.py
        $<TARGET_FILE:tst_desktop_qml> -input ${CMAKE_CURRENT_SOURCE_DIR}/tst_desktop.qml
)
set_tests_properties(qml_desktop PROPERTIES ENVIRONMENT "${test_environment};LC_ALL=pt_BR.UTF-8;LANGUAGE=pt_BR" TIMEOUT 180)
foreach(name IN ITEMS files chooser)
    add_test(NAME qml_${name}
        COMMAND ${own_place} ${DBUS_RUN_SESSION} --config-file=${PROJECT_SOURCE_DIR}/tools/nested-session-bus.conf
            -- bash ${CMAKE_CURRENT_BINARY_DIR}/own_home.sh ${support}/file_samples.py
            $<TARGET_FILE:tst_files_qml> -input ${CMAKE_CURRENT_SOURCE_DIR}/tst_${name}.qml
    )
    set_tests_properties(qml_${name} PROPERTIES
        ENVIRONMENT "${test_environment};LC_ALL=pt_BR.UTF-8;LANGUAGE=pt_BR" TIMEOUT 180)
endforeach()
