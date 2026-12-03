# AR video player - stand-alone build description.
# Written in 2026 for this repository from a static reading of the 2023 course build file (C++14,
# OpenCV). Configured and built without changes to the 2023 source on 2026-12-02 in a local Docker
# container (Ubuntu 24.04, GCC 13.3, CMake 3.28, OpenCV 4.6.0). In 2023 the program was built inside
# the course's shared CMake project, which is not included here.
cmake_minimum_required(VERSION 3.10)
project(ar_video_player CXX)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# cv::SIFT is part of the main features2d module from OpenCV 4.4.0.
find_package(OpenCV 4.4 REQUIRED)

add_executable(ar_video_player src/ar_video_player.cpp)
target_include_directories(ar_video_player PRIVATE ${OpenCV_INCLUDE_DIRS})
target_link_libraries(ar_video_player PRIVATE ${OpenCV_LIBS})
