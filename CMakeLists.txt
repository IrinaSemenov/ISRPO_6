cmake_minimum_required(VERSION 3.24)

project(BMPWaterMark LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_library(core
    src/bmp.cpp
    src/bmp.h
    src/watermark.cpp
    src/watermark.h
)
target_include_directories(core PUBLIC src)

add_executable(${PROJECT_NAME} src/main.cpp)
target_link_libraries(${PROJECT_NAME} PRIVATE core)

enable_testing()

add_executable(unit_tests tests/test_main.cpp)
target_link_libraries(unit_tests PRIVATE core)

add_test(NAME UnitTests COMMAND unit_tests)
add_test(NAME AppHelpTest COMMAND ${PROJECT_NAME} -h)
