# Disposable proof for spec 0005. Not part of the Orla product build.
cmake_minimum_required(VERSION 3.25)
project(OrlaGlass VERSION 0.1 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 6.11 REQUIRED COMPONENTS Quick Test WaylandClient)
find_package(KF6WindowSystem 6.30 REQUIRED)
find_package(LayerShellQt 6.8 REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(WAYLAND_PROTOCOLS REQUIRED wayland-protocols>=1.45)
pkg_get_variable(WAYLAND_PROTOCOLS_DIR wayland-protocols pkgdatadir)
qt_standard_project_setup(REQUIRES 6.11)

# Keep the module in a directory matching its URI so QML tooling can resolve it.
set(QT_QML_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/qml)
set(repository_dir ${CMAKE_CURRENT_SOURCE_DIR}/../..)

# Generated protocol code, kept apart from the project warnings.
qt_add_library(background_effect_protocol STATIC)
qt_generate_wayland_protocol_client_sources(background_effect_protocol
    PUBLIC_CODE
    FILES ${WAYLAND_PROTOCOLS_DIR}/staging/ext-background-effect/ext-background-effect-v1.xml
)
target_include_directories(background_effect_protocol SYSTEM INTERFACE ${CMAKE_CURRENT_BINARY_DIR})
target_link_libraries(background_effect_protocol PUBLIC Qt6::WaylandClient)

add_compile_options($<$<COMPILE_LANGUAGE:CXX>:-Wall> -Wextra -Wpedantic -Wshadow -Wconversion)

# Same start rule as the spec 0002 client: only ever run inside the nested session.
set(guard_dir ${repository_dir}/tests/nested-client/src)
qt_add_library(nested_session_guard STATIC ${guard_dir}/nested_session_guard.cpp)
target_include_directories(nested_session_guard PUBLIC ${guard_dir})
target_link_libraries(nested_session_guard PUBLIC Qt6::Core)

qt_add_library(glass_ui STATIC)
set(layout_dir ${repository_dir}/tests/layer-surfaces/src)
qt_add_qml_module(glass_ui
    URI Orla.Glass
    VERSION 1.0
    IMPORT_PATH ${repository_dir}/qml
    SOURCES
        ${layout_dir}/shell_layout.cpp ${layout_dir}/shell_layout.h
        src/blur_behind.cpp src/blur_behind.h
        src/blur_capability.cpp src/blur_capability.h
        src/rounded_region.cpp src/rounded_region.h
    QML_FILES
        qml/BackgroundSurface.qml
        qml/BarSurface.qml
        qml/DockSurface.qml
        qml/GlassFrame.qml
        qml/Main.qml
        qml/PanelSurface.qml
        qml/StateToggle.qml
)
target_include_directories(glass_ui PUBLIC src ${layout_dir})
target_link_libraries(glass_ui
    PUBLIC Qt6::Quick
    PRIVATE KF6::WindowSystem background_effect_protocol
)

qt_add_executable(orla-glass
    src/main.cpp
    src/property_channel.cpp src/property_channel.h
)
target_compile_definitions(orla-glass PRIVATE
    ORLA_QML_DIR="${repository_dir}/qml"
    ORLA_DESIGN_DIR="${repository_dir}/design"
)
target_link_libraries(orla-glass PRIVATE
    glass_uiplugin
    nested_session_guard
    LayerShellQt::Interface
    Qt6::Quick
)

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
