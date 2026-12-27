# The media (spec 0034), over files that ffmpeg makes here. There is no sound card and no server of sound in the place
# where these run, and nothing outside of /tmp can be written.
find_program(BWRAP bwrap REQUIRED)
find_program(FFMPEG ffmpeg REQUIRED)
set(own_place ${BWRAP} --die-with-parent --ro-bind / / --dev /dev --proc /proc --bind /tmp /tmp)
set(qml_tests ${PROJECT_SOURCE_DIR}/tests/qml)
set(support ${PROJECT_SOURCE_DIR}/tests/support)

set(samples ${CMAKE_CURRENT_BINARY_DIR}/samples)
add_custom_command(OUTPUT ${samples}/ready
    COMMAND Python3::Interpreter -B ${support}/media_samples.py --files ${samples}
    COMMAND ${CMAKE_COMMAND} -E touch ${samples}/ready
    DEPENDS ${support}/media_samples.py
    VERBATIM
)
add_custom_target(media_samples ALL DEPENDS ${samples}/ready)

foreach(name IN ITEMS media_library media_order media_player)
    qt_add_executable(tst_${name} ../files/own_home.h tst_${name}.cpp)
    target_include_directories(tst_${name} PRIVATE ../files)
    target_compile_definitions(tst_${name} PRIVATE
        ORLA_MEDIA_SAMPLES="${samples}" ORLA_PLAYER_ENTRY="${PROJECT_SOURCE_DIR}/apps/player/org.orla.Player.desktop.in")
    target_link_libraries(tst_${name} PRIVATE orla_player_ui Qt6::DBus Qt6::Network Qt6::Test TagLib::tag)
    add_dependencies(tst_${name} media_samples)
    add_test(NAME ${name}
        COMMAND ${own_place} ${DBUS_RUN_SESSION} --config-file=${PROJECT_SOURCE_DIR}/tools/nested-session-bus.conf
            -- $<TARGET_FILE:tst_${name}>
    )
    set_tests_properties(${name} PROPERTIES ENVIRONMENT "${test_environment};LANGUAGE=C" TIMEOUT 240)
endforeach()

# The window, in a home like the one that was measured in the prototype, with the sound of a server of its own.
qt_add_executable(tst_player_app_qml ../files/files_samples.h
    ${qml_tests}/service_samples.h ../services/simulated_services.h ${qml_tests}/tst_qml.cpp)
target_include_directories(tst_player_app_qml PRIVATE ../files ../services ${qml_tests})
target_compile_definitions(tst_player_app_qml PRIVATE
    ORLA_FILES_SAMPLES ORLA_FILES_MEASURES="reference/player.json" ORLA_VISUAL_DIR="${PROJECT_SOURCE_DIR}/tests/visual"
    ORLA_SERVICE_SAMPLES
    ORLA_BACKGROUND_PROGRAM="${support}/background_program.py" ORLA_FAKE_PLAYER="${support}/fake_player.py"
    ORLA_SIMULATED_SERVICES="${support}/simulated_services.py")
target_link_libraries(tst_player_app_qml PRIVATE
    orla_app orla_appplugin orla_files orla_files_ui orla_files_uiplugin orla_player_ui orla_player_uiplugin
    orla_icon_provider orla_services orla_surfaces orla_surfacesplugin
    Qt6::DBus Qt6::Quick Qt6::QuickTest)
add_test(NAME qml_player_app
    COMMAND ${own_place} ${DBUS_RUN_SESSION} --config-file=${PROJECT_SOURCE_DIR}/tools/nested-session-bus.conf
        -- bash $<TARGET_PROPERTY:tst_files_qml,BINARY_DIR>/own_home.sh ${support}/media_samples.py
        $<TARGET_FILE:tst_player_app_qml> -input ${CMAKE_CURRENT_SOURCE_DIR}/tst_player_app.qml
)
set_tests_properties(qml_player_app PROPERTIES
    ENVIRONMENT "${test_environment};LC_ALL=pt_BR.UTF-8;LANGUAGE=pt_BR" TIMEOUT 240)
