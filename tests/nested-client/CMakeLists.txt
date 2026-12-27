# Disposable proof client for spec 0002. Not part of the Orla product build.
cmake_minimum_required(VERSION 3.25)
project(OrlaNestedClient VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 6.11 REQUIRED COMPONENTS Quick QuickTest Test)
qt_standard_project_setup(REQUIRES 6.11)

# Keep the module in a directory matching its URI so QML tooling can resolve it.
set(QT_QML_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/qml)

add_compile_options(-Wall -Wextra -Wpedantic -Wshadow -Wconversion)

qt_add_library(nested_session_guard STATIC
    src/nested_session_guard.cpp
    src/nested_session_guard.h
)
target_include_directories(nested_session_guard PUBLIC src)
target_link_libraries(nested_session_guard PUBLIC Qt6::Core)

qt_add_library(nested_client_ui STATIC)
qt_add_qml_module(nested_client_ui
    URI Orla.NestedClient
    VERSION 1.0
    QML_FILES qml/Main.qml
)
target_link_libraries(nested_client_ui PRIVATE Qt6::Quick)

qt_add_executable(orla-nested-client src/main.cpp)
target_link_libraries(orla-nested-client PRIVATE
    nested_session_guard
    nested_client_uiplugin
    Qt6::Quick
)

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
