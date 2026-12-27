# Disposable proof for spec 0004. Not part of the Orla product build.
cmake_minimum_required(VERSION 3.25)
project(OrlaWindowList VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 6.11 REQUIRED COMPONENTS Quick Test)
find_package(KWayland 6.8 REQUIRED)
find_package(KF6Service 6.30 REQUIRED)
qt_standard_project_setup(REQUIRES 6.11)

# Keep the module in a directory matching its URI so QML tooling can resolve it.
set(QT_QML_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/qml)

add_compile_options(-Wall -Wextra -Wpedantic -Wshadow -Wconversion)

# Same start rule as the spec 0002 client: only ever run inside the nested session.
set(guard_dir ${CMAKE_CURRENT_SOURCE_DIR}/../nested-client/src)
qt_add_library(nested_session_guard STATIC ${guard_dir}/nested_session_guard.cpp)
target_include_directories(nested_session_guard PUBLIC ${guard_dir})
target_link_libraries(nested_session_guard PUBLIC Qt6::Core)

# Logic without any compositor or desktop database dependency.
qt_add_library(window_list_core STATIC
    src/app_identity.cpp src/app_identity.h
    src/window_info.h
    src/window_list_model.cpp src/window_list_model.h
    src/window_source.h
)
target_include_directories(window_list_core PUBLIC src)
target_link_libraries(window_list_core PUBLIC Qt6::Core)

qt_add_executable(orla-window-list
    src/command_channel.cpp src/command_channel.h
    src/kwin_window_source.cpp src/kwin_window_source.h
    src/main.cpp
    src/qml_types.h
    src/service_entries.cpp src/service_entries.h
)
qt_add_qml_module(orla-window-list
    URI Orla.WindowList
    VERSION 1.0
    QML_FILES qml/ActionButton.qml qml/Main.qml
)
target_link_libraries(orla-window-list PRIVATE
    nested_session_guard
    window_list_core
    KF6::Service
    Plasma::KWaylandClient
    Qt6::Quick
)

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
