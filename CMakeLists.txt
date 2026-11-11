cmake_minimum_required(VERSION 3.21)
project(AlgoMotion VERSION 1.1.0 LANGUAGES CXX)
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
    src/theme.cpp src/theme.h
    src/window.cpp src/window.h
    src/editor.cpp src/editor.h src/canvas.cpp src/canvas.h)
target_link_libraries(algomotion_ui PUBLIC algomotion_core)
qt_add_executable(AlgoMotion WIN32 src/main.cpp)
target_link_libraries(AlgoMotion PRIVATE algomotion_ui)
add_custom_target(runtime_assets ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/sdk" "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/sdk"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/examples" "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/examples"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/tools" "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/tools")
add_dependencies(AlgoMotion runtime_assets)

enable_testing()
add_executable(core_tests tests/test_core.cpp)
target_link_libraries(core_tests PRIVATE algomotion_core Qt6::Test)
add_test(NAME core COMMAND core_tests -o "${CMAKE_BINARY_DIR}/core-results.txt,txt")
set_tests_properties(core PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
add_test(NAME python_sdk COMMAND ${Python3_EXECUTABLE}
    "${CMAKE_SOURCE_DIR}/tests/test_sdk.py")
add_test(NAME python_auto COMMAND ${Python3_EXECUTABLE}
    "${CMAKE_SOURCE_DIR}/tests/test_auto_trace.py")
set_tests_properties(python_auto PROPERTIES TIMEOUT 60)
add_test(NAME language_parity COMMAND ${Python3_EXECUTABLE}
    "${CMAKE_SOURCE_DIR}/tests/test_parity.py"
    "${CMAKE_CXX_COMPILER}")
set_tests_properties(language_parity PROPERTIES TIMEOUT 90)
add_test(NAME gui_smoke COMMAND AlgoMotion --smoke-test)
set_tests_properties(gui_smoke PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;AM_IGNORE_LOCAL_SETTINGS=1" TIMEOUT 15)
add_executable(gui_tests tests/test_gui.cpp)
target_link_libraries(gui_tests PRIVATE algomotion_ui Qt6::Test)
add_test(NAME gui_interaction COMMAND gui_tests -o "${CMAKE_BINARY_DIR}/gui-results.txt,txt")
set_tests_properties(gui_interaction PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;AM_IGNORE_LOCAL_SETTINGS=1" TIMEOUT 90)
add_executable(cpp_sdk_tests tests/test_cpp_sdk.cpp)
set_target_properties(cpp_sdk_tests PROPERTIES AUTOMOC OFF)
target_include_directories(cpp_sdk_tests PRIVATE sdk/cpp)
add_test(NAME cpp_sdk COMMAND cpp_sdk_tests)
set_tests_properties(cpp_sdk PROPERTIES ENVIRONMENT "AM_TRACE_PATH=${CMAKE_BINARY_DIR}/cpp-sdk-events.jsonl")

add_executable(stl_sdk_tests tests/test_stl_sdk.cpp)
set_target_properties(stl_sdk_tests PROPERTIES AUTOMOC OFF)
target_include_directories(stl_sdk_tests PRIVATE sdk/cpp)
add_test(NAME stl_sdk COMMAND stl_sdk_tests)
set_tests_properties(stl_sdk PROPERTIES ENVIRONMENT "AM_TRACE_PATH=${CMAKE_BINARY_DIR}/stl-sdk-events.jsonl")
