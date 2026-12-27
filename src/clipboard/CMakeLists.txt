add_library(orla_clipboard_keeper STATIC clipboard_keeper.cpp clipboard_keeper.h)
target_include_directories(orla_clipboard_keeper PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(orla_clipboard_keeper PUBLIC Qt6::Gui KF6::GuiAddons)

qt_add_executable(orla_clipboard main.cpp)
orla_helper(orla_clipboard orla-clipboard)
target_link_libraries(orla_clipboard PRIVATE orla_clipboard_keeper)
