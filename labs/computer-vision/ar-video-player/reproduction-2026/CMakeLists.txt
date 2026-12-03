# AR video player - 2026 reproduction (separate from the 2023 source in ../src).
# Written in 2026 with an AI coding assistant. Built and tested on 2026-12-02 in a local Docker container (Ubuntu 24.04, GCC 13.3, CMake 3.28,
# OpenCV 4.6.0); see the README for the results.
# Requirements: CMake >= 3.10, a C++14 compiler, OpenCV >= 4.4 (SIFT is in features2d from 4.4).
cmake_minimum_required(VERSION 3.10)
project(ar_video_player_2026 CXX)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenCV 4.4 REQUIRED COMPONENTS core imgproc imgcodecs videoio highgui features2d calib3d)

add_library(ar_core STATIC src/ar_core.cpp)
target_include_directories(ar_core PUBLIC src ${OpenCV_INCLUDE_DIRS})
target_link_libraries(ar_core PUBLIC ${OpenCV_LIBS})

add_executable(ar_video_player_2026 src/main.cpp)
target_link_libraries(ar_video_player_2026 PRIVATE ar_core)

enable_testing()

# Unit and synthetic tests: no GUI, no camera, no files.
add_executable(test_ar_core tests/test_ar_core.cpp)
target_link_libraries(test_ar_core PRIVATE ar_core)
add_test(NAME ar_core_synthetic COMMAND test_ar_core)

# Command-line error handling: both runs must exit with a non-zero code.
add_test(NAME cli_no_arguments COMMAND ar_video_player_2026)
set_tests_properties(cli_no_arguments PROPERTIES WILL_FAIL TRUE)
add_test(NAME cli_missing_reference
         COMMAND ar_video_player_2026 --reference does_not_exist.png --overlay none.png
                 --input none_%03d.png --no-display)
set_tests_properties(cli_missing_reference PROPERTIES WILL_FAIL TRUE)
