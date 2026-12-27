# One test for each case, because each has its own session and they can run at the same time. The names come from the
# program itself, so that a new case is never forgotten.
file(STRINGS test_gallery.py cases REGEX "^    def test_")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS test_gallery.py)
foreach(line IN LISTS cases)
    string(REGEX REPLACE "^    def test_([a-z0-9_]+).*" "\\1" name "${line}")
    add_test(NAME gallery_${name}
        COMMAND Python3::Interpreter ${CMAKE_CURRENT_SOURCE_DIR}/test_gallery.py GalleryTest.test_${name})
    set_tests_properties(gallery_${name} PROPERTIES LABELS session TIMEOUT 300
        ENVIRONMENT "ORLA_BUILD_DIR=${CMAKE_BINARY_DIR}")
endforeach()
