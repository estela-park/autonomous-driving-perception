# 2026 test harness for the unchanged 2023 ClusterLidarPoints module.
# AI-assisted 2026 verification work (written 2026-12-02 with an AI coding assistant).
# The 2023 files in ../include and ../src are compiled as they are; this file does not change them.
cmake_minimum_required(VERSION 3.16)
project(cluster_lidar_points_test_2026 CXX)

# The 2023 P2 package set C++17. getCenters() uses a structured binding, which needs C++17.
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(OpenCV REQUIRED COMPONENTS core imgproc imgcodecs)
find_package(yaml-cpp REQUIRED)
if(TARGET yaml-cpp::yaml-cpp)
  set(YAML_CPP_TARGET yaml-cpp::yaml-cpp)
else()
  set(YAML_CPP_TARGET yaml-cpp)
endif()

set(MODULE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/.." CACHE PATH "Folder with include/ and src/ of the 2023 module")
set(DBSCAN_OUT_DIR "${CMAKE_CURRENT_BINARY_DIR}" CACHE PATH "Where the VIZ test writes its image and CSV")

# The explicit instantiations for float and double are at the end of the 2023 .cpp file.
add_library(cluster_lidar_points_2023 STATIC "${MODULE_DIR}/src/ObjectDetectionSystem/ClusterLidarPoints.cpp")
target_include_directories(cluster_lidar_points_2023 PUBLIC "${MODULE_DIR}/include" ${OpenCV_INCLUDE_DIRS})
target_link_libraries(cluster_lidar_points_2023 PUBLIC ${OpenCV_LIBS} ${YAML_CPP_TARGET})

add_executable(test_cluster_lidar_points test_cluster_lidar_points.cpp)
target_link_libraries(test_cluster_lidar_points PRIVATE cluster_lidar_points_2023)

enable_testing()
foreach(id D01 D02 D03 D04 D05 D06 D07 D08 D09 D10 D11 D12 D13 D14 D15 D16)
  add_test(NAME dbscan_${id} COMMAND test_cluster_lidar_points ${id})
endforeach()
add_test(NAME dbscan_VIZ COMMAND test_cluster_lidar_points VIZ "${DBSCAN_OUT_DIR}")
