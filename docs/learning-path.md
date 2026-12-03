# Learning path

[Portfolio home](../README.md)

This page shows where the work in this repository sits in time. It separates **course work**,
**textbook study** and **my own implementation**.

## 2023-03 – 2023-08 · Programmers Autonomous Driving Dev-Course (cohort 5)

Exact start and end dates are not recorded here. The course ran from March to August 2023.

| Period | Unit | What exists in this repository |
|---|---|---|
| Spring 2023 | C++, Linux, ROS 1 basics | Nothing: no stand-alone code of my own from this unit survives |
| May 2023 | Computer vision with OpenCV (lectures and assignments) | Image-processing excerpts (2023-05-12), AR video player (2023-05-25) |
| May 2023 | P1 · Lane detection (team) | `selectLanes` excerpt, description |
| June 2023 | Deep learning (YOLOv3), data preparation | nuScenes label tools; auto-labeling (P2) |
| June–July 2023 | P2 · Object detection and camera–LiDAR association (team) | Excerpts of my lane rules, driving control and auto-labeling code, the masking script; whole DBSCAN module with 2026 tests and association excerpt |
| July 2023 | SLAM · P3 ORB-SLAM3 environment | Dockerfiles, troubleshooting notes |
| July–August 2023 | P4 · DeepJoint final project (team of three) | Research and design document; no implementation source recovered |

Lecture examples typed along with the course are not included (see [`../labs/README.md`](../labs/README.md)).

## 2024 · Self-study: visual odometry from a textbook

In 2024 I worked through the visual-odometry chapters (ch. 7–8) of *14 Lectures on Visual SLAM*
(2nd edition) and its example code: feature-based pose estimation and direct methods.

- **This was textbook study, not my own implementation.** The example code is the book's, so none of it
  is included here.
- It is listed because it followed P3 and P4, where I used ORB-SLAM3 without implementing its front end.

## 2026 · Portfolio reproduction

The AR lab was reproduced with command-line inputs and failure checks, and a test harness was added
around the two image-processing excerpts. Both were written with an AI coding assistant and are kept
apart from the 2023 code. Their logic was first checked with Python reference models; on 2026-12-02
both were built and tested in a local Docker container on synthetic data.

## Own implementation vs. study, at a glance

| Kind | Examples |
|---|---|
| My own implementation (2023) | `selectLanes` (P1); DBSCAN module, camera–LiDAR association, object-aware driving control and handlers, missing-lane compensation, automated annotation, random RGB masking (P2; association calibration omitted); Dockerfiles (P3); AR video player structure; image-processing blocks; nuScenes scripts |
| Modification of provided code (2023) | P2 lane detector on a course template; `driveN()` reshaped from the template drive step; parts of the auto-labeling entry point and data loader |
| Research and design (2023) | P4 semantic map points; no implementation recovered |
| 2026 additions (AI-assisted) | AR reproduction, image-processing and DBSCAN test harnesses |
| Study only (not included) | Lecture examples; textbook SLAM examples (2024) |

[Portfolio home](../README.md)
