qt_add_executable(tst_theme
    prototype_style.cpp prototype_style.h
    tst_theme.cpp
)
target_compile_definitions(tst_theme PRIVATE ORLA_DESIGN_DIR="${PROJECT_SOURCE_DIR}/design")
qt_add_executable(tst_contrast tst_contrast.cpp)
target_compile_definitions(tst_contrast PRIVATE ORLA_DESIGN_DIR="${PROJECT_SOURCE_DIR}/design")

foreach(name IN ITEMS contrast theme)
    target_link_libraries(tst_${name} PRIVATE Qt6::Gui Qt6::Qml Qt6::Test)
    add_dependencies(tst_${name} orla_ui)
    add_test(NAME ${name} COMMAND tst_${name})
    set_tests_properties(${name} PROPERTIES ENVIRONMENT "${test_environment}" TIMEOUT 60)
endforeach()

# In a private bus: the notice of a change must neither come from nor reach the session of the desktop.
find_program(DBUS_RUN_SESSION dbus-run-session REQUIRED)
qt_add_executable(tst_appearance tst_appearance.cpp)
target_compile_definitions(tst_appearance PRIVATE ORLA_DATA_DIR="${PROJECT_SOURCE_DIR}/dados")
target_link_libraries(tst_appearance PRIVATE orla_settings Qt6::DBus Qt6::Test)
add_test(NAME appearance
    COMMAND ${DBUS_RUN_SESSION} --config-file=${PROJECT_SOURCE_DIR}/tools/nested-session-bus.conf
        -- $<TARGET_FILE:tst_appearance>
)
set_tests_properties(appearance PROPERTIES ENVIRONMENT "${test_environment}" TIMEOUT 60)

qt_add_executable(tst_desktop tst_desktop.cpp)
target_compile_definitions(tst_desktop PRIVATE
    ORLA_DATA_DIR="${PROJECT_SOURCE_DIR}/dados"
    ORLA_DESIGN_DIR="${PROJECT_SOURCE_DIR}/design"
)
target_link_libraries(tst_desktop PRIVATE orla_shell_ui Qt6::Test)
add_test(NAME desktop
    COMMAND ${DBUS_RUN_SESSION} --config-file=${PROJECT_SOURCE_DIR}/tools/nested-session-bus.conf
        -- $<TARGET_FILE:tst_desktop>
)
set_tests_properties(desktop PROPERTIES ENVIRONMENT "${test_environment}" TIMEOUT 60)

qt_add_executable(tst_application_icons tst_application_icons.cpp)
target_link_libraries(tst_application_icons PRIVATE orla_icon_provider Qt6::Test)
add_test(NAME application_icons COMMAND tst_application_icons)
set_tests_properties(application_icons PROPERTIES ENVIRONMENT "${test_environment}" TIMEOUT 60)

qt_add_executable(tst_clipboard_keeper tst_clipboard_keeper.cpp)
target_link_libraries(tst_clipboard_keeper PRIVATE orla_clipboard_keeper Qt6::Test)
add_test(NAME clipboard_keeper COMMAND tst_clipboard_keeper)
set_tests_properties(clipboard_keeper PROPERTIES ENVIRONMENT "${test_environment}" TIMEOUT 60)

# In the private bus too, because the database of applications tells other programs when it changes.
qt_add_executable(tst_launcher tst_launcher.cpp)
target_link_libraries(tst_launcher PRIVATE orla_launcher KF6::Service Qt6::DBus Qt6::Test)
add_test(NAME launcher
    COMMAND ${DBUS_RUN_SESSION} --config-file=${PROJECT_SOURCE_DIR}/tools/nested-session-bus.conf
        -- $<TARGET_FILE:tst_launcher>
)
set_tests_properties(launcher PROPERTIES ENVIRONMENT "${test_environment}" TIMEOUT 60)

qt_add_executable(tst_shell fake_workspace.h tst_shell.cpp)
target_link_libraries(tst_shell PRIVATE orla_shell_ui Qt6::Test)
add_test(NAME shell
    COMMAND ${DBUS_RUN_SESSION} --config-file=${PROJECT_SOURCE_DIR}/tools/nested-session-bus.conf
        -- $<TARGET_FILE:tst_shell>
)
set_tests_properties(shell PROPERTIES ENVIRONMENT "${test_environment}" TIMEOUT 60)

foreach(name IN ITEMS folder_shower window_places)
    qt_add_executable(tst_${name} tst_${name}.cpp)
    target_link_libraries(tst_${name} PRIVATE orla_shell_ui Qt6::Test)
    add_test(NAME ${name}
        COMMAND ${DBUS_RUN_SESSION} --config-file=${PROJECT_SOURCE_DIR}/tools/nested-session-bus.conf
            -- $<TARGET_FILE:tst_${name}>
    )
    set_tests_properties(${name} PROPERTIES ENVIRONMENT "${test_environment}" TIMEOUT 60)
endforeach()

qt_add_executable(tst_overview fake_workspace.h tst_overview.cpp)
target_link_libraries(tst_overview PRIVATE orla_shell_ui Qt6::Test)
add_test(NAME overview
    COMMAND ${DBUS_RUN_SESSION} --config-file=${PROJECT_SOURCE_DIR}/tools/nested-session-bus.conf
        -- $<TARGET_FILE:tst_overview>
)
set_tests_properties(overview PROPERTIES ENVIRONMENT "${test_environment}" TIMEOUT 60)

qt_add_executable(tst_overview_layout tst_overview_layout.cpp)
target_compile_definitions(tst_overview_layout PRIVATE ORLA_DESIGN_DIR="${PROJECT_SOURCE_DIR}/design")
target_link_libraries(tst_overview_layout PRIVATE orla_shell_ui Qt6::Qml Qt6::Test)
qt_add_executable(tst_window_place tst_window_place.cpp)
target_link_libraries(tst_window_place PRIVATE orla_window_place Qt6::Test)
foreach(name IN ITEMS overview_layout window_place)
    add_test(NAME ${name} COMMAND tst_${name})
    set_tests_properties(${name} PROPERTIES ENVIRONMENT "${test_environment}" TIMEOUT 60)
endforeach()

qt_add_executable(tst_shortcuts fake_registry.h tst_shortcuts.cpp)
target_link_libraries(tst_shortcuts PRIVATE orla_shell_ui Qt6::Test)
add_test(NAME shortcuts
    COMMAND ${DBUS_RUN_SESSION} --config-file=${PROJECT_SOURCE_DIR}/tools/nested-session-bus.conf
        -- $<TARGET_FILE:tst_shortcuts>
)
set_tests_properties(shortcuts PROPERTIES ENVIRONMENT "${test_environment}" TIMEOUT 60)

# What the shell tells the lock screen, and the part of the lock screen that reads it.
qt_add_executable(tst_lock_shell tst_lock_shell.cpp)
target_link_libraries(tst_lock_shell PRIVATE KF6::ConfigCore orla_shell_ui Qt6::Test)
qt_add_executable(tst_lock_content
    ${PROJECT_SOURCE_DIR}/src/lock/reader/lock_content.cpp ${PROJECT_SOURCE_DIR}/src/lock/reader/lock_content.h
    tst_lock_content.cpp
)
target_include_directories(tst_lock_content PRIVATE ${PROJECT_SOURCE_DIR}/src/lock/reader ${PROJECT_SOURCE_DIR}/src/services)
target_link_libraries(tst_lock_content PRIVATE Qt6::DBus Qt6::Quick Qt6::Test)
foreach(name IN ITEMS lock_content lock_shell)
    add_test(NAME ${name}
        COMMAND ${DBUS_RUN_SESSION} --config-file=${PROJECT_SOURCE_DIR}/tools/nested-session-bus.conf
            -- $<TARGET_FILE:tst_${name}>
    )
    set_tests_properties(${name} PROPERTIES ENVIRONMENT "${test_environment}" TIMEOUT 60)
endforeach()

foreach(name IN ITEMS preference_copy settings_services)
    qt_add_executable(tst_${name} fake_registry.h other_shell.h tst_${name}.cpp)
    target_link_libraries(tst_${name} PRIVATE KF6::ConfigCore orla_settings_ui Qt6::Test)
    add_test(NAME ${name}
        COMMAND ${DBUS_RUN_SESSION} --config-file=${PROJECT_SOURCE_DIR}/tools/nested-session-bus.conf
            -- $<TARGET_FILE:tst_${name}>
    )
    set_tests_properties(${name} PROPERTIES ENVIRONMENT "${test_environment}" TIMEOUT 60)
endforeach()

qt_add_executable(tst_models tst_models.cpp)
target_link_libraries(tst_models PRIVATE orla_shell_ui Qt6::Test)
qt_add_executable(tst_digit_keys tst_digit_keys.cpp)
target_link_libraries(tst_digit_keys PRIVATE orla_compositor PkgConfig::xkbcommon Qt6::Test)
qt_add_executable(tst_rounded_region tst_rounded_region.cpp)
target_link_libraries(tst_rounded_region PRIVATE orla_surfaces Qt6::Test)
foreach(name IN ITEMS digit_keys models rounded_region)
    add_test(NAME ${name} COMMAND tst_${name})
    set_tests_properties(${name} PROPERTIES ENVIRONMENT "${test_environment}" TIMEOUT 30)
endforeach()

qt_add_executable(tst_restart_policy tst_restart_policy.cpp)
target_link_libraries(tst_restart_policy PRIVATE orla_session_parts Qt6::Test)
add_test(NAME restart_policy COMMAND tst_restart_policy)
set_tests_properties(restart_policy PROPERTIES ENVIRONMENT "${test_environment}" TIMEOUT 30)

# With a bus of its own, where nobody else has a session.
qt_add_executable(tst_session_start tst_session_start.cpp)
target_link_libraries(tst_session_start PRIVATE orla_session_parts Qt6::Test)
add_test(NAME session_start
    COMMAND ${DBUS_RUN_SESSION} --config-file=${PROJECT_SOURCE_DIR}/tools/nested-session-bus.conf
        -- $<TARGET_FILE:tst_session_start>
)
set_tests_properties(session_start PROPERTIES ENVIRONMENT "${test_environment}" TIMEOUT 60)

add_test(NAME supervisor
    COMMAND Python3::Interpreter ${CMAKE_CURRENT_SOURCE_DIR}/test_supervisor.py $<TARGET_FILE:orla_session>)
set_tests_properties(supervisor PROPERTIES TIMEOUT 60)

qt_add_executable(tst_places tst_places.cpp)
target_compile_definitions(tst_places PRIVATE
    ORLA_DESIGN_DIR="${PROJECT_SOURCE_DIR}/design"
    ORLA_SCRIPT_DIR="${PROJECT_SOURCE_DIR}/kwin/scripts/orla-windows/contents/ui"
)
target_link_libraries(tst_places PRIVATE Qt6::Qml Qt6::Test)
add_test(NAME places COMMAND tst_places)
set_tests_properties(places PROPERTIES ENVIRONMENT "${test_environment}" TIMEOUT 60)

qt_add_executable(tst_frame
    prototype_style.cpp prototype_style.h
    tst_frame.cpp
)
target_compile_definitions(tst_frame PRIVATE ORLA_DESIGN_DIR="${PROJECT_SOURCE_DIR}/design")
target_link_libraries(tst_frame PRIVATE orla_content_area orla_frame Qt6::Qml Qt6::Test)
add_dependencies(tst_frame orla_ui)
add_test(NAME frame
    COMMAND ${DBUS_RUN_SESSION} --config-file=${PROJECT_SOURCE_DIR}/tools/nested-session-bus.conf
        -- $<TARGET_FILE:tst_frame>
)
set_tests_properties(frame PROPERTIES ENVIRONMENT "${test_environment}" TIMEOUT 60)

qt_add_executable(tst_display_layout tst_display_layout.cpp)
target_link_libraries(tst_display_layout PRIVATE orla_services Qt6::Test)
add_test(NAME display_layout COMMAND tst_display_layout)
set_tests_properties(display_layout PROPERTIES ENVIRONMENT "${test_environment}" TIMEOUT 60)
