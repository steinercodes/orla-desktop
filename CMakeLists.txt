cmake_minimum_required(VERSION 3.25)
# C only for the code that wayland-scanner generates.
project(Orla VERSION 0.1.2 HOMEPAGE_URL https://github.com/steinercodes/orla-desktop LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(ORLA_SANITIZE "Build with the address and undefined behavior sanitizers" OFF)

find_package(Qt6 6.11 REQUIRED COMPONENTS Concurrent DBus LinguistTools Multimedia Network Qml Quick ShaderTools WaylandClient)
find_package(KDecoration3 6.8 REQUIRED)
find_package(KF6Config 6.33 REQUIRED)
find_package(KF6CoreAddons 6.33 REQUIRED)
find_package(KF6DBusAddons 6.33 REQUIRED)
find_package(KF6GlobalAccel 6.33 REQUIRED)
find_package(KF6GuiAddons 6.33 REQUIRED)
find_package(KF6IdleTime 6.33 REQUIRED)
find_package(KF6KIO 6.33 REQUIRED)
find_package(KF6Screen 6.8 REQUIRED)
find_package(KF6Service 6.33 REQUIRED)
find_package(KF6WindowSystem 6.33 REQUIRED)
find_package(KWayland 6.8 REQUIRED)
find_package(LayerShellQt 6.8 REQUIRED)
find_package(PkgConfig REQUIRED)
find_package(PolkitQt6-1 0.200 REQUIRED)
find_package(TagLib 2.3 REQUIRED)
pkg_check_modules(crypt REQUIRED IMPORTED_TARGET libcrypt>=4.4)
pkg_check_modules(xkbcommon REQUIRED IMPORTED_TARGET xkbcommon>=1.8)
pkg_check_modules(pipewire REQUIRED IMPORTED_TARGET libpipewire-0.3>=1.4)
pkg_check_modules(polkit REQUIRED IMPORTED_TARGET polkit-gobject-1>=120)
pkg_check_modules(pulse REQUIRED IMPORTED_TARGET libpulse>=17)
pkg_check_modules(systemd REQUIRED IMPORTED_TARGET libsystemd>=255)
pkg_check_modules(wayland_client REQUIRED IMPORTED_TARGET wayland-client)
qt_standard_project_setup(REQUIRES 6.11)

# Every module in a directory matching its URI, so that one import path serves programs, tests and tools.
set(QT_QML_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/qml)

add_compile_options(-Wall -Wextra -Wpedantic -Wshadow -Wconversion)
# Where it was built is not for the person that uses it.
add_compile_options(-ffile-prefix-map=${CMAKE_BINARY_DIR}/= -ffile-prefix-map=${PROJECT_SOURCE_DIR}/=)
if(ORLA_SANITIZE)
    add_compile_options(-fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
endif()

# KWin finds scripts in this directory of data.
file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/share)
file(CREATE_LINK ${PROJECT_SOURCE_DIR}/kwin ${CMAKE_BINARY_DIR}/share/kwin SYMBOLIC)

# The build directory looks like an installation, so that each program finds its own files in the same way in both.
include(GNUInstallDirs)
set(CMAKE_INSTALL_RPATH ${CMAKE_INSTALL_PREFIX}/lib/orla)
install(DIRECTORY kwin/ DESTINATION share/kwin)

# What a person or the login starts.
function(orla_program target name)
    set_target_properties(${target} PROPERTIES OUTPUT_NAME ${name} RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
    install(TARGETS ${target} RUNTIME DESTINATION bin)
endfunction()

# What only another program of Orla starts.
function(orla_helper target name)
    set_target_properties(${target} PROPERTIES OUTPUT_NAME ${name} RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib/orla)
    install(TARGETS ${target} RUNTIME DESTINATION lib/orla)
endfunction()

# What several of them share, and the module of QML that "plugin" brings, which has everything but the files of its
# directory in itself. "library" may be the plugin itself.
function(orla_shared_module library plugin directory)
    if(NOT library STREQUAL plugin)
        set_target_properties(${library} PROPERTIES LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib/orla)
        install(TARGETS ${library} LIBRARY DESTINATION lib/orla NAMELINK_SKIP)
    endif()
    install(TARGETS ${plugin} LIBRARY DESTINATION ${QT6_INSTALL_QML}/${directory})
    install(FILES ${QT_QML_OUTPUT_DIRECTORY}/${directory}/qmldir ${QT_QML_OUTPUT_DIRECTORY}/${directory}/${library}.qmltypes
        DESTINATION ${QT6_INSTALL_QML}/${directory})
endfunction()

# And decorations and effects in subdirectories of this one.
function(orla_kwin_plugin target directory name)
    set_target_properties(${target} PROPERTIES
        PREFIX ""
        OUTPUT_NAME ${name}
        LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/plugins/${directory}
    )
    install(TARGETS ${target} LIBRARY DESTINATION ${QT6_INSTALL_PLUGINS}/${directory})
    # KWin has no sanitizers, and cannot load what needs them.
    if(ORLA_SANITIZE)
        target_compile_options(${target} PRIVATE -fno-sanitize=all)
        target_link_options(${target} PRIVATE -fno-sanitize=all)
    endif()
endfunction()

add_subdirectory(qml/Orla)
add_subdirectory(src/compositor)
add_subdirectory(src/clipboard)
add_subdirectory(src/corners)
add_subdirectory(src/decoration)
add_subdirectory(src/overview)
add_subdirectory(src/launcher)
add_subdirectory(src/lock)
add_subdirectory(src/settings)
add_subdirectory(src/sound-filter)
add_subdirectory(src/services)
add_subdirectory(src/calendar)
add_subdirectory(src/pictures)
add_subdirectory(src/files)
add_subdirectory(src/notices)
add_subdirectory(src/shortcuts)
add_subdirectory(src/session)
add_subdirectory(src/recovery)
add_subdirectory(src/surfaces)
add_subdirectory(src/shell)
add_subdirectory(src/login)
add_subdirectory(src/portal)
add_subdirectory(src/switcher)
add_subdirectory(src/app)
add_subdirectory(apps/calculator)
add_subdirectory(apps/calendar)
add_subdirectory(apps/clock)
add_subdirectory(apps/files)
add_subdirectory(apps/gallery)
add_subdirectory(apps/notes)
add_subdirectory(apps/notices)
add_subdirectory(apps/player)
add_subdirectory(apps/settings)
add_subdirectory(examples/gallery)

include(CTest)
if(BUILD_TESTING)
    find_package(Qt6 6.11 REQUIRED COMPONENTS QuickTest Test)
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    set(test_environment "QML_IMPORT_PATH=${QT_QML_OUTPUT_DIRECTORY}" "QT_QPA_PLATFORM=offscreen" "QT_FORCE_STDERR_LOGGING=1"
        "ORLA_COMPOSITOR_CONFIG=") # Has a value when they run in a session of Orla.
    # Nothing of the person who runs them, also when a test forgets to have a home of its own.
    foreach(kind IN ITEMS config data state cache)
        string(TOUPPER ${kind} name)
        list(APPEND test_environment "XDG_${name}_HOME=${CMAKE_BINARY_DIR}/tests/nobody/${kind}")
    endforeach()
    # The library of NVIDIA needs the addresses that the sanitizer keeps for itself. There the processor decodes, and the
    # other builds test the card.
    if(ORLA_SANITIZE)
        set(test_decoder "QT_FFMPEG_DECODING_HW_DEVICE_TYPES=,")
        list(APPEND test_environment ${test_decoder})
    endif()
    add_subdirectory(tests/unit)
    add_subdirectory(tests/calculator)
    add_subdirectory(tests/calendar)
    add_subdirectory(tests/clock)
    add_subdirectory(tests/services)
    add_subdirectory(tests/files)
    add_subdirectory(tests/media)
    add_subdirectory(tests/notes)
    add_subdirectory(tests/notices)
    add_subdirectory(tests/pictures)
    add_subdirectory(tests/qml)
    add_subdirectory(tests/visual)
    add_subdirectory(tests/gallery)
    add_subdirectory(tests/shell)
    add_subdirectory(tests/login)
    add_subdirectory(tests/portals)
    add_subdirectory(tests/session)
endif()
