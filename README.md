# Autonomous Driving Perception

**C++ · Computer Vision · Robotics · Sensor Fusion**

Engineering portfolio from the Programmers Autonomous Driving Dev-Course (cohort 5, March–August 2023), covering perception and driving control on a ROS1 Xycar, visual SLAM environments, semantic mapping design, and computer vision labs.

This repository documents my individual implementations and contributions to team projects, supported by recovered historical evidence and separate verification in 2026. Historical code is preserved as whole files or excerpts; later AI-assisted reproductions and test harnesses are explicitly identified.

<p align="center">
  <a href="assets/demos/00_hero_traffic_light_stop_and_go_v3.mp4"><img src="assets/demos/00_hero_traffic_light_stop_and_go_v3.gif" width="640" alt="Animated banner. Left: 2023 footage of a Xycar model car stopped at a red traffic light, the light turning green, and the car driving on past it. Right: an explanatory panel with three steps, Red light, Green light and Go, highlighting the current step."></a>
</p>

*2023 team-vehicle footage, cropped and annotated in 2026. The green-light frame is briefly held for clarity; the overlay is illustrative, not telemetry, and the clip does not measure response time or demonstrate a full autonomous lap.*

[Higher-quality MP4](assets/demos/00_hero_traffic_light_stop_and_go_v3.mp4) · [Driving-control details](projects/p2-object-detection-sensor-fusion/driving-control/README.md)

## Featured Engineering Work

| Engineering work | My contribution |
|---|---|
| [Object-aware Driving Control](projects/p2-object-detection-sensor-fusion/driving-control/README.md) | C++ control architecture separating lane following (`driveN`) from object-specific responses (`driveO`), with missing-lane compensation. |
| [LiDAR DBSCAN](projects/p2-object-detection-sensor-fusion/cluster-lidar-points/README.md) | C++ density-based clustering implementation for projected 2D LiDAR points, without an external clustering library. |
| [Camera–LiDAR Association](projects/p2-object-detection-sensor-fusion/camera-lidar-association/README.md) | Inverse-homography projection of cluster centres into camera pixels, class association and debug visualization. |
| [Human-in-the-loop Annotation](projects/p2-object-detection-sensor-fusion/auto-labeling/README.md) | AutoLabel program and iterative annotation workflow using YOLO draft labels and human review. |
| [Random RGB Pixel Masking](projects/p2-object-detection-sensor-fusion/random-rgb-masking/README.md) | Python utility that masks selected class regions with random RGB values and removes their labels. |
| [AR Video Overlay](labs/computer-vision/ar-video-player/README.md) | C++/OpenCV pipeline design integrating feature matching, homography estimation and mask-based video compositing. |

## Featured System Architecture — P2

[![Separate P2 driving-control and Camera–LiDAR association paths; purple highlights personal implementation.](assets/figures/01_p2_system_architecture.png)](assets/figures/01_p2_system_architecture.png)

*Retrospective architecture of the 2023 P2 system, redrawn in 2026. Lane and YOLO detections feed driving control; the Camera–LiDAR association output was not used for driving decisions.*

## Projects

| Project | Period | Focus |
|---|---|---|
| [P1 · Lane Detection](projects/p1-lane-detection/README.md) | May 2023 | Connected-component lane selection and separate Hough processing for left and right lanes. |
| [P2 · Object Detection & Sensor Fusion](projects/p2-object-detection-sensor-fusion/README.md) | Jun–Jul 2023 | Lane detector evolution, object-aware control, LiDAR clustering, association and annotation utilities. |
| [P3 · Dockerized ORB-SLAM3](projects/p3-orb-slam3-environment/README.md) | Jul 2023 | Historical Docker build environment and X11/Pangolin troubleshooting; not rebuilt in 2026. |
| [P4 · DeepJoint Semantic Mapping](projects/p4-deepjoint-semantic-slam/README.md) | Jul–Aug 2023 | Proposed semantic class propagation from 2D keypoints to 3D map points; implementation not verified. |

See the [P1 → P2 algorithm lineage](docs/lineage-p1-to-p2.md).

## Computer Vision Labs & Utilities

| Work | Focus |
|---|---|
| [AR Video Player](labs/computer-vision/ar-video-player/README.md) | Original 2023 live demonstration and separate 2026 C++ reproduction. |
| [Image Processing Exercises](labs/computer-vision/image-processing-exercises/README.md) | Sub-pixel edge refinement and percentile contrast stretching. |
| [nuScenes Label Tools](tools/nuscenes-label-tools/README.md) | Historical dataset conversion and label-noise scripts; not run in 2026. |

## Verification Highlights

Local Docker verification in 2026 (Ubuntu 24.04, GCC 13.3, OpenCV 4.6.0), using synthetic inputs:

| Component | Result |
|---|---|
| Original C++ DBSCAN | 17/17 CTest cases passed. |
| AI-assisted AR reproduction | 3/3 CTest cases passed. |
| Original sub-pixel block | 8/8 internal checks passed. |
| Original stretching block | 6/7 internal checks passed; empty input threw an OpenCV exception. |
| Original RGB masking script | 10,000 target pixels changed; zero outside. |

The original AR source built in 2026, but functional re-execution was blocked by missing historical inputs. These checks do not measure vehicle performance or model accuracy. See [verification records](docs/verification/README.md) and [visual evidence provenance](assets/README.md).

## Contributions & source availability

My claims are limited to specific implementations, modifications and design contributions, not entire team systems. The original DBSCAN module and its 2026 test harness are included, along with an excerpt of the Camera–LiDAR association module. Other historical code is excerpted where necessary. This is not a complete runnable vehicle stack.

See [contributions](CONTRIBUTIONS.md) and [third-party notices](THIRD_PARTY_NOTICES.md).
