# Labs

[Portfolio home](../README.md)

Course assignments from the Programmers Autonomous Driving Dev-Course (cohort 5, March–August 2023).
They are **separate from the four main projects** in [`../projects/`](../projects/).

Each lab keeps the 2023 code unchanged. Where an assignment was built on course-provided code, only my
part is included, and the README says which part that is. Work added in 2026 is in separate folders and
is labelled as 2026 work.

| Lab | What it shows | My part | Content |
|---|---|---|---|
| [`computer-vision/ar-video-player`](computer-vision/ar-video-player/) | Planar AR overlay: SIFT matching, ratio test, RANSAC homography with an inlier gate, perspective-warped compositing (C++/OpenCV) | Program structure, filtering and acceptance logic, two-stage homography, mask compositing. The feature and geometry operations are OpenCV calls. | Full 2023 file (account name removed from two paths); CMakeLists.txt; notes. Separately, a 2026 reproduction with CLI inputs, failure checks and synthetic tests. **Status:** historical demonstration recovered; original build passed, re-execution blocked; original assignment distribution not recovered for comparison. |
| [`computer-vision/image-processing-exercises`](computer-vision/image-processing-exercises/) | Sub-pixel edge refinement with a three-point parabola; percentile contrast stretching | One block in each assignment | 2023 excerpts (not standalone), plus a 2026 test harness that compiles them unchanged |

The original AR source built in local Docker in 2026, but functional re-execution was blocked by missing historical inputs. The separate AR reproduction and image-processing harness were tested on synthetic inputs (Ubuntu 24.04, GCC 13.3, OpenCV 4.6.0), including one failed stretching check. The AR page also contains a recovered historical live demonstration excerpt.

Related tools: [`../tools/nuscenes-label-tools`](../tools/nuscenes-label-tools/) — nuScenes → YOLO
label conversion and label-noise scripts (2023, no data included).

The lane-object selection used in P1 started as a small stand-alone prototype. It is described in
[`../docs/lineage-p1-to-p2.md`](../docs/lineage-p1-to-p2.md), not as a separate lab.

## What is not here, and why

- **Lecture examples** (basic OpenCV operations, filters, geometric transforms): typed along with the
  course, not my own design.
- **Textbook SLAM examples** (2024 self-study of *14 Lectures on Visual SLAM*, ch. 7–8): third-party
  code. The study is noted in [`../docs/learning-path.md`](../docs/learning-path.md).
- **Other students' work** in the course repository: not mine to publish.
- **Images and videos used in 2023**: their origin is unknown, so they are not included. A recovered AR demonstration excerpt is included separately; the original input files are not distributed.

[Portfolio home](../README.md)
