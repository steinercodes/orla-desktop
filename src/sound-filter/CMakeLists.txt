qt_add_executable(orla_sound_filter main.cpp)
orla_helper(orla_sound_filter orla-sound-filter)
target_link_libraries(orla_sound_filter PRIVATE PkgConfig::pipewire)
