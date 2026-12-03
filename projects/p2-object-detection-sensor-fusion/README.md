# P2 · Object Detection & Sensor Fusion

[Portfolio home](../../README.md)

**ROS1 · Xycar · C++ / Python · June–July 2023**

A team project combining camera-based lane keeping and traffic-object responses on a Xycar with a camera and 2D LiDAR. I developed six perception, control and data-preparation components. The repository preserves my own historical code where redistribution is permitted; it is not a complete runnable vehicle stack.

## My engineering contributions

| Module | My contribution | Source status |
|---|---|---|
| [Lane detector](lane-detector/README.md) | P1 object-based lane selection evolved into P2 ROI and lane/stop-line rules | Excerpt |
| [Object-aware driving control](driving-control/README.md) | `driveN` / `driveO` architecture, missing-lane compensation and class handlers | Excerpt |
| [LiDAR DBSCAN](cluster-lidar-points/README.md) | Whole clustering module, from neighbourhood search to cluster centres | Whole module + 2026 tests |
| [Camera–LiDAR association](camera-lidar-association/README.md) | Inverse projection, class assignment and debug views | Header + implementation excerpt |
| [Automated annotation](auto-labeling/README.md) | AutoLabel program and iterative annotation workflow | Excerpts |
| [Random RGB pixel masking](random-rgb-masking/README.md) | Whole class-specific masking and label-removal utility | Whole script |

I also corrected the LiDAR projection formula in two blocks of `drawLidarPoint`; the rest of that function is not claimed.

## Code flow in the final 2023 snapshot

[![Two separate P2 paths: lane and YOLO detections feed driving dispatch; LiDAR clustering and camera association end in debug views. Purple marks personal implementation.](../../assets/figures/01_p2_system_architecture.png)](../../assets/figures/01_p2_system_architecture.png)

*2023 system, retrospective architecture redrawn in 2026. Lane and YOLO detections feed control; the Camera–LiDAR association path does not.*

The control path uses lane positions and the widest YOLO detection box. The association path computes LiDAR cluster centres and matches them to camera detections, but its output and the resulting distances are not used for control. The association debug display calls are commented out in the final run loop. This distinction is central to interpreting the system.

## Evidence by module

| Evidence | Scope |
|---|---|
| Historical driving frames | Traffic-light stop and departure sequence, not proof of autonomous completion or every handler |
| Recorded sensor data | Separate later recorded node version; 2026 reconstructions do not establish the final snapshot's runtime |
| DBSCAN / masking | 2026 synthetic checks of original code |
| Association | C++ compilation and separate synthetic adapter characterization; recorded-data Python reconstruction is separate; calibrated runtime not run |
| Annotation | Recovered CVAT screenshots of a 2023 task, likely captured in 2024; individual annotation provenance unknown |

No model accuracy, lap time or vehicle latency measurements are claimed. See the detailed module pages and [verification index](../../docs/verification/README.md).

## Attribution and source availability

YOLOv3/TensorRT, calibration, the course node template, PID and speed control are not my implementations. The subscriber `RTSubscriber` is not claimed; its sentinel and clamps were implemented jointly. Team commit accounts alone do not establish authorship. The original team-project author headers are preserved. I independently implemented DBSCAN and the association logic; the teammate’s homography values are omitted. DBSCAN has a separate 2026 test harness. Other excerpts are not standalone.

See [contributions](../../CONTRIBUTIONS.md) and [historical role diagram and corrections](../../docs/architecture/README.md).

## Related engineering work

[P1 → P2 lineage](../../docs/lineage-p1-to-p2.md) · [Verification records](../../docs/verification/README.md)

[Portfolio home](../../README.md)
