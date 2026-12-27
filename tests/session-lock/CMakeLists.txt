# Disposable proof for spec 0010. Not part of the Orla product build.
cmake_minimum_required(VERSION 3.25)
project(OrlaSessionLock VERSION 0.1 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 6.11 REQUIRED COMPONENTS Core Quick QuickTest Test)
find_package(PkgConfig REQUIRED)
pkg_check_modules(PAM REQUIRED IMPORTED_TARGET pam)
qt_standard_project_setup(REQUIRES 6.11)

set(repository_dir ${CMAKE_CURRENT_SOURCE_DIR}/../..)

add_compile_options($<$<COMPILE_LANGUAGE:CXX>:-Wall> -Wextra -Wpedantic -Wshadow -Wconversion)

add_library(lab_script STATIC pam/lab_script.cpp pam/lab_script.h)
target_include_directories(lab_script PUBLIC pam)
set_target_properties(lab_script PROPERTIES POSITION_INDEPENDENT_CODE ON AUTOMOC OFF)

# Only works inside the laboratory. There is no install rule on purpose.
add_library(pam_orla_lab MODULE pam/pam_orla_lab.cpp)
set_target_properties(pam_orla_lab PROPERTIES PREFIX "" CXX_VISIBILITY_PRESET hidden AUTOMOC OFF)
target_link_libraries(pam_orla_lab PRIVATE lab_script PkgConfig::PAM)

# What the session may tell the lock screen. The real sources come in a later stage.
add_library(lock_cards STATIC cards/lock_cards.cpp cards/lock_cards.h)
target_include_directories(lock_cards PUBLIC cards)
target_link_libraries(lock_cards PUBLIC Qt6::Core)

enable_testing()
add_subdirectory(tests)
