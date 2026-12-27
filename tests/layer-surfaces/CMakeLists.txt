# Disposable proof for spec 0003. Not part of the Orla product build.
cmake_minimum_required(VERSION 3.25)
project(OrlaLayerSurfaces VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 6.11 REQUIRED COMPONENTS Quick Test)
find_package(LayerShellQt 6.8 REQUIRED)
qt_standard_project_setup(REQUIRES 6.11)

# Keep the module in a directory matching its URI so QML tooling can resolve it.
set(QT_QML_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/qml)

add_compile_options(-Wall -Wextra -Wpedantic -Wshadow -Wconversion)

# Same start rule as the spec 0002 client: only ever run inside the nested session.
set(guard_dir ${CMAKE_CURRENT_SOURCE_DIR}/../nested-client/src)
qt_add_library(nested_session_guard STATIC ${guard_dir}/nested_session_guard.cpp)
target_include_directories(nested_session_guard PUBLIC ${guard_dir})
target_link_libraries(nested_session_guard PUBLIC Qt6::Core)

qt_add_library(layer_surfaces_ui STATIC)
qt_add_qml_module(layer_surfaces_ui
    URI Orla.LayerSurfaces
    VERSION 1.0
    SOURCES
        src/input_region.cpp src/input_region.h
        src/shell_layout.cpp src/shell_layout.h
    QML_FILES
        qml/BackgroundSurface.qml
        qml/BarSurface.qml
        qml/DockSurface.qml
        qml/EdgeReservation.qml
        qml/Main.qml
        qml/PanelSurface.qml
        qml/ProofButton.qml
)
target_include_directories(layer_surfaces_ui PUBLIC src)
target_link_libraries(layer_surfaces_ui PUBLIC Qt6::Quick)

qt_add_executable(orla-layer-surfaces src/main.cpp)
target_link_libraries(orla-layer-surfaces PRIVATE
    nested_session_guard
    layer_surfaces_uiplugin
    LayerShellQt::Interface
    Qt6::Quick
)

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
