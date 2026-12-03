# Contributions

Author: Stella Park.

This file lists **the parts I implemented, modified or integrated** in course and team projects from
2023. It does not claim authorship or copyright of whole team files. Where a team file is mentioned, its
existing copyright header and author list stay as they are in the original. Confirming that I wrote a
part is not the same as having the right to publish it; publication is decided separately for each file.

The **Public** column says what this repository contains for each item:

- *excerpt*: the original lines, unchanged, with a short 2026 header comment;
- *file*: the whole 2023 file;
- *withheld*: the code exists but is not published yet (the reason is given);
- *not included*: described only.

Work added in 2026 (a reproduction and a test harness) is listed separately at the end. It is not 2023
work.

## Tags

| Tag | Meaning |
|---|---|
| `PERSONAL_IMPLEMENTATION` | written by me |
| `PERSONAL_MODIFICATION` | my changes to existing (template or earlier) code |
| `PERSONAL_INTEGRATION` | my wiring of modules into a node or pipeline |
| `INHERITED_PERSONAL_CODE` | my earlier code carried into a later project |
| `MIXED_AUTHORSHIP` | my part and a teammate's part in the same code, stated separately |
| `TEMPLATE_CODE` | course template, not claimed |
| `TEAM_CODE` | a teammate's work, not claimed |
| `THIRD_PARTY_CODE` | external project, not claimed |
| `AUTHORSHIP_UNCONFIRMED` | first author not established, not claimed |
| `2026_AI_ASSISTED` | written in 2026 with an AI coding assistant, separate from the 2023 code |

---

## P1 · Lane detection (ROS1, Xycar, May 2023)

Status: **Historical Implementation · Source Excerpt.**

| Area | Where | Tag | Public |
|---|---|---|---|
| Object-level lane selection: ROI, Gaussian blur, a filled rectangle over the LiDAR region of the image, Otsu threshold, closing, `connectedComponentsWithStats`, left/right rules by object size and horizontal position, contour extraction | `HoughTransformCustom1::selectLanes` | PERSONAL_IMPLEMENTATION | excerpt: [`select_lanes.excerpt.cpp`](projects/p1-lane-detection/src/select_lanes.excerpt.cpp) |
| Splitting the frame into a left and a right lane region and running the Hough step on each one; connecting `selectLanes` as the source of those regions; `-1` for a side without lines | `HoughTransformCustom1::getLanePosition` | MIXED_AUTHORSHIP: this structure is mine. A teammate later refactored the function (the current `HoughLinesP` calls and the split into two detector files); that refactor is not claimed | withheld: the two authors' lines are known per change, not per line |
| Line-parameter and position calculation | `getLineParameters`, `getLinePositionX` | PERSONAL_MODIFICATION of template functions (contains a known formula error, see below) | not included |
| LiDAR-related configuration keys and members | `setConfiguration` (3 lines), header members | PERSONAL_MODIFICATION | not included |

Not claimed:

- the template node, the class skeleton and `drawLines`;
- the teammate's refactor of `getLanePosition`;
- `kHoughRho` / `kHoughTheta`: the same values appear in teammates' headers;
- any P1 driving routine. P1's link to P2 is the lane detector, not P2's normal-driving routine
  `driveN()`.

Known limitations, kept as they were:

- `getLineParameters` reads `HoughLinesP` end points as (rho, theta).
- A typo (`salectLanes`), an undefined name (`lineIndices`) and `cv::CV_8UC1` may stop this snapshot
  from compiling.
- `kHoughTheta = CV_PI` gives a single angle bin.

A Python re-implementation was written in 2026 for portfolio figures. It is a reconstruction, not the
2023 code, and it is not part of this repository.

## P2 · Object detection and camera–LiDAR association on Xycar (ROS1, June–July 2023)

Status: **Historical Implementation · Whole DBSCAN module and selected source excerpts.** Runtime evidence varies by module; see the
[P2 README](projects/p2-object-detection-sensor-fusion/README.md#evidence-by-module).

### Representative contributions

1. **Connected-component-based lane detection.** The object-based lane selection from P1, carried into
   the P2 lane detector, plus the new P2 detection rules and the code I added while tuning on the track.
2. **Object-aware driving control architecture.** Designed and implemented an object-aware driving
   control architecture that separates normal lane following (driveN) from class-specific object
   response (driveO), integrating missing-lane compensation and traffic-related driving handlers.
3. **C++ DBSCAN implementation.** The whole `ClusterLidarPoints` module.
4. **Camera–LiDAR association and visualization.** The association logic in `AlignCamBEV` and its BEV
   debug views.
5. **Automated annotation pipeline.** A program that runs the current YOLOv3 model on unlabelled images
   and writes draft label files.
6. **Random RGB pixel masking.** A data-augmentation script that turns one class into background.

A smaller contribution: I corrected the LiDAR coordinate projection formula.

### Detail

The DBSCAN and association source headers list the team members as a project convention; I independently implemented the algorithms. The original headers are preserved. Teammate calibration values are excluded.

| # | Area | Where | Tag | Public |
|---|---|---|---|---|
| 1 | Lane detector: P1 object-based selection carried over and reworked, ROI processing with an adaptive threshold and a static mask, size/position rules for left, right and stop-line objects, lane-position output, rule thresholds in YAML | `HoughTransformLaneDetectorThetaparam::processRoI`, `divideLines`, `getLanePosition`, `getLinePositionX`, lane keys in `setConfiguration` | INHERITED_PERSONAL_CODE / PERSONAL_MODIFICATION on a course template. Lines that match the template are not claimed | excerpt: [`thetaparam_lane_rules.excerpt.cpp`](projects/p2-object-detection-sensor-fusion/lane-detector/thetaparam_lane_rules.excerpt.cpp); the 17 template-matching lines are left out |
| 2 | Driving control: `driveN()` for normal lane following and `driveO()` for class-specific response; `driveO()` selects a handler by class ID and falls back to `driveN()`, so driving returns to lane following after an object is handled | `ObjectDetectionSystem::driveO`, branch in `run`, `driveN` | PERSONAL_IMPLEMENTATION. `driveN` is my reshaping of the template drive step; the PID controller and template drive code are not claimed | excerpt: [`object_detection_system.excerpt.cpp`](projects/p2-object-detection-sensor-fusion/driving-control/object_detection_system.excerpt.cpp) (`driveO` and the branch in `run`); `driveN` is not included because it holds the template drive step |
| 2 | Handlers: turn signs, stop line and crosswalk, traffic light (red pixels in HLS); toy car and dynamic obstacle (written, calls disabled in the final snapshot) | `handleRoundabout`, `handleHault`, `handleTrafficLight`, `handleToyCar`, `handleDynamicObs` | PERSONAL_IMPLEMENTATION | excerpt (same file) |
| 2 | Missing-lane compensation: one lane missing → rebuilt from the other lane and the lane width; both missing → image centre (steer straight) | `correctMissingLanes`, and the lane-position block of `run` that calls it | PERSONAL_IMPLEMENTATION / PERSONAL_MODIFICATION | excerpt (same file) |
| 2 | Module wiring into the node | `ObjectDetectionSystem` constructor, `run` | PERSONAL_INTEGRATION | the `run` blocks are in the excerpt; the constructor is not included |
| 3 | DBSCAN for 2D LiDAR points without an external clustering library (it uses OpenCV point types and yaml-cpp for configuration) | `ClusterLidarPoints` (whole module) | PERSONAL_IMPLEMENTATION. The file header also names two teammates; it is kept | whole module and separate 2026 tests: [source and verification](projects/p2-object-detection-sensor-fusion/cluster-lidar-points/README.md). Compiled and tested in 2026 (16 functional synthetic checks and one visualization case; CTest 17/17) |
| 4 | BEV → camera-pixel mapping with the inverse homography, point-in-box test, class per LiDAR cluster, class colour table, BEV debug views including the overlay of cluster centres and detection boxes | `AlignCamBEV::transferPT`, `isInRange`, `assignCls`, `getBEVpts`, `getBEVmap` | PERSONAL_IMPLEMENTATION. Camera calibration, the homography and its values are a teammate's (TEAM_CODE) | header and [implementation excerpt](projects/p2-object-detection-sensor-fusion/camera-lidar-association/README.md), excluding teammate homography values |
| 5 | Automated annotation: the `AutoLabel` class that runs YOLOv3 inference on unlabelled images, converts the kept boxes to YOLO labels (`xyxy_to_xywh`) and writes one annotation file per image; the label-path branch of the dataset loader; the `auto-label` mode in `main.py` | `AutoLabel` (`demo.py`), `xyxy_to_xywh` (`tools.py`), non-training branch of `yolodata.py`, `auto_label` (`main.py`) | PERSONAL_IMPLEMENTATION / PERSONAL_MODIFICATION on the YOLOv3 training code used in the course | excerpts: the label-writing block [`write_yolo_labels.excerpt.py`](projects/p2-object-detection-sensor-fusion/auto-labeling/write_yolo_labels.excerpt.py) and [`xyxy_to_xywh.excerpt.py`](projects/p2-object-detection-sensor-fusion/auto-labeling/xyxy_to_xywh.excerpt.py). The rest is withheld: it sits inside the YOLOv3 base repository, which has no license file |
| 6 | Random RGB pixel masking: every box of one class is covered with per-pixel random RGB noise and removed from the label file, so the region becomes background | `masking.py` (whole file) | PERSONAL_IMPLEMENTATION | file: [`masking.py`](projects/p2-object-detection-sensor-fusion/random-rgb-masking/masking.py) |
| — | Corrected the LiDAR coordinate projection formula | two blocks inside `ObjectDetectionSystem::drawLidarPoint` | PERSONAL_MODIFICATION (the rest of the function is not claimed) | not included: a small change inside a function whose other lines are not claimed |
| — | Empty-detection sentinel and box clamps in the detection subscriber | `RTSubscriber::getbBox` | MIXED_AUTHORSHIP: implemented jointly with a teammate | withheld |

Not claimed:

- the course node template: skeleton, image callback, speed control, the PID controller, filters and
  the template drive step inside `driveN()`;
- camera calibration, the homography and their values, and `calibrate_image()` / `warp_image()`;
- `RTSubscriber`, the subscriber that turns YOLOv3-TensorRT detections into `[cls, x, y, w, h]`
  lists. It was probably written by another teammate, and its first author is not confirmed. Only the
  joint sentinel and clamps above are mine in part;
- the YOLOv3 model, training code, loss, NMS and TensorRT node, and common libraries;
- manual labelling. I built the automatic labelling program; I did not do the manual labelling.

Notes:

- **The association was not used for driving.** In the final snapshot, `getBEVpts` is computed, but the
  driving decision uses the widest detection box.
- **Two representations of "no object".** By design, `driveN()` handles normal driving and `driveO()`
  handles objects. The run loop expects an empty list when nothing is detected, but
  `RTSubscriber::getbBox` returns one entry `[-1, -1, -1, -1, -1]` instead, so the empty-list check
  never fires. Normal driving therefore goes through `driveO()`, whose default branch calls
  `driveN()`, and lane following keeps working. This describes the final code; it was not a
  deliberate fix.
- **Disabled handlers.** The calls to `handleToyCar` and `handleDynamicObs` are commented out. The Toy Car handler was repeatedly enabled and disabled during physical trials, according to my recollection; which handlers were active in a particular competition run is not claimed.
- **`assignCls` follows the last box in the list.** A later box that does not contain the point resets an
  earlier match to 6 (no match). This is left unfixed; a separate AI-assisted synthetic adapter confirmed it and the empty-list fault in December 2026. The details, including the coordinate-system mix in
  `getDistances`, are in the
  [association module](projects/p2-object-detection-sensor-fusion/camera-lidar-association/README.md#technical-retrospective).
- **Calibration** was not fully solved.
- **Masking:** no effect on detection accuracy was measured, so none is claimed.
- The labelling workflow was human-in-the-loop. It was not active learning.

## P3 · ORB-SLAM3 build environment in Docker (July 2023)

Status: **Historical Build Environment · Not Revalidated.**

| Area | Where | Tag | Public |
|---|---|---|---|
| Ubuntu 18.04 image with OpenCV 3.2.0 (contrib, GTK), Pangolin and Boost 1.80.0 built from source, then the ORB-SLAM3 build; variants without easy_profiler and with evo | `Dockerfile`, `woEasy_Dockerfile`, `whEVODockerfile`, `settings/docker-compose.yml` | PERSONAL_IMPLEMENTATION | file (with a 2026 header comment) |
| Build script with the easy_profiler build and install, `make -j2` | `build.sh`, `ORB_SLAM3/woEasy_build.sh` | derived from the upstream build order; my own lines not yet compared | not included: held until compared with upstream |
| Build and run troubleshooting record | [`docs/TROUBLESHOOTING.md`](projects/p3-orb-slam3-environment/docs/TROUBLESHOOTING.md) | PERSONAL_IMPLEMENTATION (rewritten in 2026 from my 2023 log) | file |

ORB-SLAM3 is GPLv3 and is not included. My ORB-SLAM3 working copy also contains edits that match my
build log: Eigen include paths, `<unistd.h>`, the OpenCV version check, easy_profiler blocks and debug
output. I do not claim them until they are compared with upstream. If they are confirmed, they will be
published only as GPLv3 patches.

Not done: no fresh-machine rebuild, no full-sequence tracking evidence, no trajectory evaluation (no
ATE/RPE numbers).

## P4 · DeepJoint — semantic labels for map points (July–August 2023)

Status: **Research & Design · Implementation Not Verified.** No implementation source was found in the
available archive or in the team repository, and no quantitative evaluation exists. I narrowed the
team's goal to one question: can the segmentation class at a keypoint be stored on its ORB-SLAM map
point? Then I outlined a design that uses the existing `KeyFrame` ↔ `MapPoint` correspondence and colours
points by class. Teammates' implementation work in that project is theirs and is not listed here. See
[`projects/p4-deepjoint-semantic-slam/README.md`](projects/p4-deepjoint-semantic-slam/README.md).

---

## Labs (course assignments, May 2023)

| Lab | My part | Not mine | Public |
|---|---|---|---|
| [AR video player](labs/computer-vision/ar-video-player/) | The program structure (five functions), the match filter, the homography acceptance gate, the two-stage homography, mask-based compositing and per-frame failure handling | Feature detection, matching, RANSAC, warping and video I/O are OpenCV library calls. I recall no shared starter code; the original assignment distribution was not recovered for comparison. | file (account name removed from two path strings). Status: historical demo recovered; built in 2026; functional re-execution blocked |
| [Sub-pixel edge refinement](labs/computer-vision/image-processing-exercises/subpixel-edge-detection/) | The three-point interpolation block | The rest of the assignment file (course-provided) | excerpt |
| [Percentile stretching](labs/computer-vision/image-processing-exercises/percentile-stretching/) | `histogram_stretching_mod()` | `calcGrayHist()` (lecture code), `main()` | excerpt |

## 2026 additions (not 2023 work)

| Item | What it is | Tag | Public |
|---|---|---|---|
| [AR reproduction](labs/computer-vision/ar-video-player/reproduction-2026/) | The 2023 AR pipeline with command-line inputs, failure checks and synthetic tests. Same algorithm and thresholds. | `2026_AI_ASSISTED` | files. Built in 2026; CTest 3 / 3 passed. |
| [Image-processing harness](labs/computer-vision/image-processing-exercises/harness-2026/) | Wrappers that compile the two 2023 excerpts unchanged, a new `calcGrayHist()`, synthetic tests | `2026_AI_ASSISTED` | files. Built in 2026; sub-pixel 8 / 8 passed, stretching 6 / 7 (an empty image makes the 2023 function throw; reported as a failure) |

## Tools (June 2023)

| Tool | My part | Public |
|---|---|---|
| [nuScenes label tools](tools/nuscenes-label-tools/) | All five scripts: front-camera filtering, image copying, nuScenes → YOLO label conversion with a KITTI-style class mapping, label-noise injection | files (2023 versions; the account name was removed from path strings) |

---

## Withheld or not included, and why

| What | Why | What would change it |
|---|---|---|
| P1 `getLanePosition` | Mixed authorship: my structure and a teammate's refactor are known per change, not per line | — |
| The rest of the P1 and P2 node and detector files | Course template code and teammates' code. My own blocks from these files are published as excerpts | — |
| Rest of the P2 auto-labeling code (`AutoLabel` class, loader branch, `auto_label()`) | It sits inside a YOLOv3 training repository that has no license file | A license from that repository's owner |
| Teammates' calibration and homography values | They are not my work | — |
| P2 `RTSubscriber` | Not claimed (first author not confirmed) | — |
| P3 `build.sh`, `woEasy_build.sh` and the ORB-SLAM3 edits | They may derive from upstream GPLv3 code | An upstream diff (edits would go out as GPLv3 patches only) |
| ORB-SLAM3, YOLOv3 and other upstream code | Third-party code | — |
| Datasets, model weights, full original recordings, the 2023 AR input image and overlay video, team presentation material | Rights unknown, or not mine | — |

## Evidence used

- my own account of each part, reviewed again in 2026 (see the corrections below)
- commit history where it exists: P1, the course assignment repository and the team repositories,
  reviewed read-only in 2026. In the P2 team repository, commits were made from whichever account was
  signed in at the time, so the commit account alone does not show who wrote a line
- comparison with template, earlier and team versions of the same files
- a role diagram I drew in April 2024, about nine months after P2 (supporting evidence only; see
  [`docs/architecture/`](docs/architecture/))
- my portfolio document

## Corrections made in 2026

- `RTSubscriber` is no longer claimed. The 2024 role diagram marks it as mine, but it was probably
  written by another teammate. Only the empty-detection sentinel and the box clamps are listed, as a
  joint implementation.
- P1 `getLanePosition` is listed as mixed: the left/right split, the `selectLanes` connection and the
  `-1` handling are mine; the later refactor is a teammate's.
- `ClusterLidarPoints` is claimed as a whole module, not only its DBSCAN functions.
- `masking.py` is claimed as a whole file; its earlier "under review" note is resolved.
- The auto-labeling claim now covers the whole automatic labelling program, not only the label-writing
  block.
- `correctMissingLanes` and the lane-position block of `run` are now claimed. They had been marked as
  unconfirmed.
- The header of `write_yolo_labels.excerpt.py` had called `xyxy_to_xywh` a base-repository utility. The
  function is mine; the header was corrected and the function is now published.

## Recovered visual evidence

The [visual evidence index](assets/README.md) distinguishes historical demonstration frames, later reconstructions and synthetic verification. The CVAT screenshots concern a June 2023 task and were likely captured in April 2024; neither annotation authorship nor AutoLabel provenance is established. The original AR input media are not included. The source and the separate AI-assisted 2026 code are identified independently from historical evidence.
