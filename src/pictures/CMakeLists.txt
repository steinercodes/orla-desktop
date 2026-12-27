# How an image provider answers from another thread.
qt_add_library(orla_picture_answer STATIC picture_answer.cpp picture_answer.h)
set_target_properties(orla_picture_answer PROPERTIES POSITION_INDEPENDENT_CODE ON) # For the libraries of files and notices.
target_include_directories(orla_picture_answer PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(orla_picture_answer PUBLIC Qt6::Quick)
