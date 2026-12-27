# Inside a nested KWin without a window, because the "offscreen" platform has no shaders for the shadows.
set(run_in_session Python3::Interpreter ${PROJECT_SOURCE_DIR}/tests/support/run_in_session.py
    --import-path ${QT_QML_OUTPUT_DIRECTORY})

foreach(name IN ITEMS controls icons)
    qt_add_executable(tst_${name} picture.cpp picture.h tst_${name}.cpp)
    target_compile_definitions(tst_${name} PRIVATE
        ORLA_VISUAL_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
        ORLA_OUTPUT_DIR="${CMAKE_CURRENT_BINARY_DIR}/output"
    )
    target_link_libraries(tst_${name} PRIVATE Qt6::Quick Qt6::Test)
    add_dependencies(tst_${name} orla_ui)
endforeach()

# The graphics driver and RectangularShadow of Qt 6.12 leave memory behind when a program ends, in places that cannot be
# named to the sanitizer. The other tests, which draw without the driver, look for leaks.
set(session_environment "ASAN_OPTIONS=detect_leaks=0")

add_test(NAME controls COMMAND ${run_in_session} --height 1920 $<TARGET_FILE:tst_controls>)
set_tests_properties(controls PROPERTIES LABELS session TIMEOUT 300 ENVIRONMENT "${session_environment}")

qt_add_executable(tst_shell_drawing picture.cpp picture.h tst_shell_drawing.cpp ../services/simulated_services.h)
target_include_directories(tst_shell_drawing PRIVATE ../services)
target_compile_definitions(tst_shell_drawing PRIVATE
    ORLA_VISUAL_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
    ORLA_OUTPUT_DIR="${CMAKE_CURRENT_BINARY_DIR}/output"
)
target_compile_definitions(tst_shell_drawing PRIVATE
    ORLA_DESIGN_DIR="${PROJECT_SOURCE_DIR}/design"
    ORLA_FAKE_PLAYER="${PROJECT_SOURCE_DIR}/tests/support/fake_player.py"
    ORLA_SIMULATED_SERVICES="${PROJECT_SOURCE_DIR}/tests/support/simulated_services.py"
    ORLA_QML_DIR="${QT_QML_OUTPUT_DIRECTORY}"
)
add_dependencies(tst_shell_drawing orla_switcher)
target_link_libraries(tst_shell_drawing PRIVATE
    orla_shell_ui orla_shell_uiplugin orla_surfaces orla_surfacesplugin Qt6::Quick Qt6::Test)
add_test(NAME shell_drawing
    COMMAND ${run_in_session} --width 2560 --height 1080 $<TARGET_FILE:tst_shell_drawing>)
set_tests_properties(shell_drawing PROPERTIES LABELS session TIMEOUT 300 ENVIRONMENT "${session_environment}")

foreach(percent IN ITEMS 100 125 150 200)
    math(EXPR whole "${percent} / 100")
    math(EXPR hundredths "${percent} % 100")
    add_test(NAME icons_${percent}
        COMMAND ${run_in_session} --width 2000 --height 1200 --scale ${whole}.${hundredths} $<TARGET_FILE:tst_icons>)
    set_tests_properties(icons_${percent} PROPERTIES LABELS session TIMEOUT 300
        ENVIRONMENT "${session_environment};ORLA_SCALE=${percent}")
endforeach()
