cmake_minimum_required(VERSION 3.21)
project(AlgoMotion VERSION 1.0.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets Test)
find_package(Python3 3.9 REQUIRED COMPONENTS Interpreter)
file(TO_CMAKE_PATH "${Python3_EXECUTABLE}" AM_PYTHON_PATH)

add_library(algomotion_core
    src/model.cpp src/model.h src/runner.cpp src/runner.h)
target_link_libraries(algomotion_core PUBLIC Qt6::Widgets)
target_include_directories(algomotion_core PUBLIC src)
target_compile_definitions(algomotion_core PUBLIC
    AM_SOURCE_ROOT="${CMAKE_CURRENT_SOURCE_DIR}"
    AM_DEFAULT_PYTHON="${AM_PYTHON_PATH}"
    AM_DEFAULT_CXX="${CMAKE_CXX_COMPILER}")

add_library(algomotion_ui
    src/window.cpp src/window.h
    src/editor.cpp src/editor.h src/canvas.cpp src/canvas.h)
target_link_libraries(algomotion_ui PUBLIC algomotion_core)
qt_add_executable(AlgoMotion WIN32 src/main.cpp)
target_link_libraries(AlgoMotion PRIVATE algomotion_ui)
add_custom_command(TARGET AlgoMotion POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/sdk" "$<TARGET_FILE_DIR:AlgoMotion>/sdk"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/examples" "$<TARGET_FILE_DIR:AlgoMotion>/examples")

enable_testing()
add_executable(core_tests tests/test_core.cpp)
target_link_libraries(core_tests PRIVATE algomotion_core Qt6::Test)
add_test(NAME core COMMAND core_tests)
set_tests_properties(core PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
add_test(NAME python_sdk COMMAND ${Python3_EXECUTABLE}
    "${CMAKE_SOURCE_DIR}/tests/test_sdk.py")
add_test(NAME language_parity COMMAND ${Python3_EXECUTABLE}
    "${CMAKE_SOURCE_DIR}/tests/test_parity.py"
    "${CMAKE_CXX_COMPILER}")
set_tests_properties(language_parity PROPERTIES TIMEOUT 90)
add_test(NAME gui_smoke COMMAND AlgoMotion --smoke-test)
set_tests_properties(gui_smoke PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 15)
add_executable(gui_tests tests/test_gui.cpp)
target_link_libraries(gui_tests PRIVATE algomotion_ui Qt6::Test)
add_test(NAME gui_interaction COMMAND gui_tests)
set_tests_properties(gui_interaction PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 90)
