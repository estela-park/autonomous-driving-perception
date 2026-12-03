# Test harness (2026) for the two unchanged 2023 image-processing excerpts.
# Written in 2026 with an AI coding assistant. Built and tested on 2026-12-02 in a local Docker container (Ubuntu 24.04, GCC 13.3, CMake 3.28,
# OpenCV 4.6.0); see the README for the results.
# Requirements: CMake >= 3.10, C++14, OpenCV >= 3.4.
cmake_minimum_required(VERSION 3.10)
project(image_processing_harness_2026 CXX)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenCV REQUIRED COMPONENTS core imgproc)

# The wrappers #include the 2023 excerpts from ../subpixel-edge-detection/src and
# ../percentile-stretching/src; those files are not compiled on their own.
add_library(historical_blocks STATIC src/subpixel_block_2023.cpp src/stretching_block_2023.cpp)
target_include_directories(historical_blocks PUBLIC src ${OpenCV_INCLUDE_DIRS})
target_link_libraries(historical_blocks PUBLIC ${OpenCV_LIBS})

enable_testing()
add_executable(test_subpixel tests/test_subpixel.cpp)
target_link_libraries(test_subpixel PRIVATE historical_blocks)
add_test(NAME subpixel_2023_block COMMAND test_subpixel)

add_executable(test_stretching tests/test_stretching.cpp)
target_link_libraries(test_stretching PRIVATE historical_blocks)
add_test(NAME stretching_2023_function COMMAND test_stretching)
