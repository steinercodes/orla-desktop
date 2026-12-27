# Disposable proof for spec 0008. Not part of the Orla product build.
cmake_minimum_required(VERSION 3.25)
project(OrlaMonitorsScale VERSION 0.1 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 6.11 REQUIRED COMPONENTS Quick Test WaylandClient)
find_package(KF6Screen 6.8 REQUIRED)
# Used by the surfaces of spec 0005, and needed here because its static libraries are linked here.
find_package(KF6WindowSystem 6.30 REQUIRED)
find_package(LayerShellQt 6.8 REQUIRED)
qt_standard_project_setup(REQUIRES 6.11)

# The surfaces of spec 0005, without their tests.
set(BUILD_TESTING OFF)
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../glass glass EXCLUDE_FROM_ALL)
set(BUILD_TESTING ON)

# Keep the module in a directory matching its URI so QML tooling can resolve it.
set(QT_QML_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/qml)
set(repository_dir ${CMAKE_CURRENT_SOURCE_DIR}/../..)

add_compile_options(-Wall -Wextra -Wpedantic -Wshadow -Wconversion)

qt_add_library(monitors_ui STATIC)
qt_add_qml_module(monitors_ui
    URI Orla.Monitors
    VERSION 1.0
    IMPORT_PATH ${repository_dir}/qml ${CMAKE_CURRENT_BINARY_DIR}/glass/qml
    SOURCES
        src/output_model.cpp src/output_model.h
        src/output_placement.cpp src/output_placement.h
    QML_FILES
        qml/Main.qml
        qml/OutputSurfaces.qml
)
target_include_directories(monitors_ui PUBLIC src)
target_link_libraries(monitors_ui PUBLIC Qt6::Quick PRIVATE LayerShellQt::Interface)

qt_add_library(primary_output STATIC
    src/primary_output.cpp src/primary_output.h
    src/primary_output_monitor.cpp src/primary_output_monitor.h
)
target_include_directories(primary_output PUBLIC src)
target_link_libraries(primary_output PUBLIC Qt6::Core PRIVATE KF6::Screen)

set(glass_src ${CMAKE_CURRENT_SOURCE_DIR}/../glass/src)
qt_add_executable(orla-monitors
    src/main.cpp
    ${glass_src}/property_channel.cpp ${glass_src}/property_channel.h
)
target_include_directories(orla-monitors PRIVATE ${glass_src})
target_compile_definitions(orla-monitors PRIVATE
    ORLA_QML_DIR="${repository_dir}/qml"
    ORLA_DESIGN_DIR="${repository_dir}/design"
)
target_link_libraries(orla-monitors PRIVATE
    glass_uiplugin
    monitors_uiplugin
    nested_session_guard
    primary_output
    Qt6::Quick
)

enable_testing()
add_subdirectory(tests)
