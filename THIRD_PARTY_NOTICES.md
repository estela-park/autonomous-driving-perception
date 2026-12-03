# Third-Party Notices

The external software below is referenced, used via APIs, or installed by build files. Its upstream source and binaries are not bundled. Check upstream terms before redistributing derived builds or Docker images.

## Used by the code in this repository

| Software | Used by | How |
|---|---|---|
| OpenCV | AR video player (2023 and the 2026 reproduction), image-processing excerpts and the 2026 harness, P1 excerpt | API calls only. OpenCV 4.5 and later are under the Apache License 2.0; earlier versions are under the 3-clause BSD license. |
| yaml-cpp | DBSCAN module and 2026 tests | C++ dependency; MIT. |
| pandas | nuScenes label tools | imported by the scripts |
| NumPy, Pillow | P2 `masking.py` | imported by the script, not redistributed. Pillow is under the MIT-CMU (HPND) license. |
| NumPy, opencv-python | 2026 Python reference checks (`reproduction-2026/tests/python_reference/`, `harness-2026/python_reference/`) | imported by the scripts, not redistributed. NumPy is under the BSD-3-Clause license. opencv-python bundles OpenCV and other libraries; see the license files shipped with the package. |

## Downloaded or installed by the P3 Dockerfiles (not included)

| Software | Notes |
|---|---|
| Ubuntu 18.04 base image and its apt packages | base image and apt packages |
| OpenCV 3.2.0 and opencv_contrib 3.2.0 | cloned and built from source |
| Pangolin | cloned without a pinned version |
| Boost 1.80.0 | downloaded and built from source (Boost Software License 1.0) |
| Eigen (`libeigen3-dev`) | apt package |
| Qt 5 (`qt5-default`) | apt package |
| ORB-SLAM3 V1.0 | **GPLv3.** Copied into the image from a local working copy, which is not included here. Any change of mine to ORB-SLAM3 would be published only as a GPLv3 patch. |
| easy_profiler | built by the build script (not included) |
| pip for Python 2.7, evo 1.12.0 | `whEVODockerfile` only |

## Mentioned in the documentation (not included)

| Item | Notes |
|---|---|
| Course template code (Programmers Autonomous Driving Dev-Course) | P1/P2 ROS node templates and assignment code. Not redistributed. |
| YOLOv3 PyTorch training code used in the course | Base of the auto-labeling work. The repository has no license file, so none of its code is included. Only two parts that I wrote (the label-writing block and `xyxy_to_xywh`) are shown. The model, training code, loss and NMS are not claimed. |
| YOLOv3 TensorRT ROS node on the vehicle (based on NVIDIA samples) and its message definitions | Named only |
| ROS 1 (roscpp) | Used by the P2 node and modules. The P2 excerpts call into them; neither is included |
| PyTorch | Used by the auto-labeling code. Named only |
| nuScenes | Dataset terms apply to the data. No data or derived labels are included. |
| KITTI | Dataset terms apply to the data. No data is included. |
| *14 Lectures on Visual SLAM* (2nd ed.) example code | Studied in 2024. Not included. See `docs/learning-path.md`. |
