# The session around the shell: what the login starts, what keeps the shell open, and how both know that it is alive.
qt_add_library(orla_session_parts STATIC
    close_on_signals.cpp close_on_signals.h
    compositor_probe.cpp compositor_probe.h
    exit_codes.h
    heartbeat.cpp heartbeat.h
    missing_libraries.cpp missing_libraries.h
    requirements.cpp requirements.h
    restart_policy.cpp restart_policy.h
    session_environment.cpp session_environment.h
    session_start.cpp session_start.h
)
target_include_directories(orla_session_parts PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(orla_session_parts PUBLIC Qt6::Core Qt6::DBus PRIVATE KF6::DBusAddons)

qt_add_executable(orla_session main.cpp)
target_link_libraries(orla_session PRIVATE orla_session_parts)
orla_helper(orla_session orla-session)

qt_add_executable(orla_start start.cpp)
target_link_libraries(orla_start PRIVATE orla_session_parts PkgConfig::systemd)
orla_program(orla_start orla-start)

install(FILES ${PROJECT_SOURCE_DIR}/resources/login/orla.desktop DESTINATION share/wayland-sessions)
install(FILES ${PROJECT_SOURCE_DIR}/resources/login/orla-session.target DESTINATION lib/systemd/user)
# For whoever wants the login screen of Orla. Nothing reads them from there.
foreach(model greetd.toml orla-login.conf LEIA.md)
    install(FILES ${PROJECT_SOURCE_DIR}/modelos/${model} DESTINATION share/doc/orla-desktop)
endforeach()
install(DIRECTORY ${PROJECT_SOURCE_DIR}/resources/session/ DESTINATION share/orla/compositor)
