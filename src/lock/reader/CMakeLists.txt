# What the lock screen reads from the session. It goes into the program that guards the password, so it needs little.
qt_add_library(orla_lock SHARED)
qt_add_qml_module(orla_lock
    URI Orla.Lock
    VERSION 1.0
    PLUGIN_TARGET orla_lock
    DEPENDENCIES QtQuick
    SOURCES
        lock_content.cpp lock_content.h
)
target_include_directories(orla_lock PRIVATE ${PROJECT_SOURCE_DIR}/src/services) # Only pending_call.h.
target_link_libraries(orla_lock PRIVATE Qt6::DBus Qt6::Quick)
orla_shared_module(orla_lock orla_lock Orla/Lock)
