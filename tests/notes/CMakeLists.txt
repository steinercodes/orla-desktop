# The notes (spec 0029), with real files. As in tests/files, nothing outside of /tmp can be written, and /mnt is another
# disc with only 3 MB.
find_program(BWRAP bwrap REQUIRED)
set(own_place ${BWRAP} --die-with-parent --ro-bind / / --dev /dev --proc /proc --bind /tmp /tmp --size 3145728 --tmpfs /mnt)

foreach(name IN ITEMS note_text note_document note_list)
    qt_add_executable(tst_${name} ../files/own_home.h tst_${name}.cpp)
    target_include_directories(tst_${name} PRIVATE ../files)
    target_link_libraries(tst_${name} PRIVATE orla_notes_ui Qt6::Test)
    add_test(NAME ${name}
        COMMAND ${own_place} ${DBUS_RUN_SESSION} --config-file=${PROJECT_SOURCE_DIR}/tools/nested-session-bus.conf
            -- $<TARGET_FILE:tst_${name}>
    )
    set_tests_properties(${name} PROPERTIES ENVIRONMENT "${test_environment};LANGUAGE=C" TIMEOUT 90)
endforeach()

# The window, in the home that the tests of the files have, without anything in its folders.
set(qml_tests ${PROJECT_SOURCE_DIR}/tests/qml)
set(files_tests ${PROJECT_SOURCE_DIR}/tests/files)
qt_add_executable(tst_notes_qml ${files_tests}/files_samples.h ${qml_tests}/tst_qml.cpp)
target_include_directories(tst_notes_qml PRIVATE ${files_tests})
target_compile_definitions(tst_notes_qml PRIVATE
    ORLA_FILES_SAMPLES ORLA_FILES_MEASURES="reference/notes.json" ORLA_VISUAL_DIR="${PROJECT_SOURCE_DIR}/tests/visual")
target_link_libraries(tst_notes_qml PRIVATE
    orla_app orla_appplugin orla_files orla_icon_provider orla_notes_ui orla_notes_uiplugin orla_surfaces orla_surfacesplugin
    Qt6::Quick Qt6::QuickTest)
add_test(NAME qml_notes_app
    COMMAND ${own_place} ${DBUS_RUN_SESSION} --config-file=${PROJECT_SOURCE_DIR}/tools/nested-session-bus.conf
        -- bash $<TARGET_PROPERTY:tst_files_qml,BINARY_DIR>/own_home.sh ${PROJECT_SOURCE_DIR}/tests/support/file_samples.py
        $<TARGET_FILE:tst_notes_qml> -input ${CMAKE_CURRENT_SOURCE_DIR}/tst_notes_app.qml
)
set_tests_properties(qml_notes_app PROPERTIES
    ENVIRONMENT "${test_environment};LC_ALL=pt_BR.UTF-8;LANGUAGE=pt_BR" TIMEOUT 180)
