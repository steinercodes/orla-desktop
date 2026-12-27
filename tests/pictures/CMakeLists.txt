# The gallery (spec 0033), over pictures that are made here. Nothing outside of /tmp can be written, so that no mistake
# of a test reaches the pictures or the trash of a person.
find_program(BWRAP bwrap REQUIRED)
set(own_place ${BWRAP} --die-with-parent --ro-bind / / --dev /dev --proc /proc --bind /tmp /tmp)
set(qml_tests ${PROJECT_SOURCE_DIR}/tests/qml)
set(support ${PROJECT_SOURCE_DIR}/tests/support)

foreach(name IN ITEMS picture_file pictures)
    qt_add_executable(tst_${name} sample_pictures.h ../files/own_home.h tst_${name}.cpp)
    target_include_directories(tst_${name} PRIVATE ../files)
    target_link_libraries(tst_${name} PRIVATE orla_app orla_files orla_gallery_ui orla_picture_answer orla_settings Qt6::DBus Qt6::Quick Qt6::Test)
    add_test(NAME ${name}
        COMMAND ${own_place} ${DBUS_RUN_SESSION} --config-file=${PROJECT_SOURCE_DIR}/tools/nested-session-bus.conf
            -- $<TARGET_FILE:tst_${name}>
    )
    set_tests_properties(${name} PROPERTIES ENVIRONMENT "${test_environment};LANGUAGE=C" TIMEOUT 90)
endforeach()

# The window, in a home like the one that was measured in the prototype.
qt_add_executable(tst_gallery_app_qml ../files/files_samples.h ${qml_tests}/tst_qml.cpp)
target_include_directories(tst_gallery_app_qml PRIVATE ../files ${qml_tests})
target_compile_definitions(tst_gallery_app_qml PRIVATE
    ORLA_FILES_SAMPLES ORLA_FILES_MEASURES="reference/gallery.json" ORLA_VISUAL_DIR="${PROJECT_SOURCE_DIR}/tests/visual")
target_link_libraries(tst_gallery_app_qml PRIVATE
    orla_app orla_appplugin orla_files orla_files_ui orla_files_uiplugin orla_gallery_ui orla_gallery_uiplugin
    orla_icon_provider orla_surfaces orla_surfacesplugin Qt6::DBus Qt6::Quick Qt6::QuickTest)
add_test(NAME qml_gallery_app
    COMMAND ${own_place} ${DBUS_RUN_SESSION} --config-file=${PROJECT_SOURCE_DIR}/tools/nested-session-bus.conf
        -- bash $<TARGET_PROPERTY:tst_files_qml,BINARY_DIR>/own_home.sh ${support}/picture_samples.py
        $<TARGET_FILE:tst_gallery_app_qml> -input ${CMAKE_CURRENT_SOURCE_DIR}/tst_gallery_app.qml
)
set_tests_properties(qml_gallery_app PROPERTIES
    ENVIRONMENT "${test_environment};LC_ALL=pt_BR.UTF-8;LANGUAGE=pt_BR" TIMEOUT 180)
