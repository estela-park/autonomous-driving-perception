# P2 · Camera–LiDAR Association

[Portfolio home](../../../README.md) / [P2 overview](../README.md)

**Historical C++ implementation · implementation excerpt included · separate synthetic adapter verification**

## Overview & my contribution

I implemented the `AlignCamBEV` association core, class assignment and debug views to relate LiDAR clusters to camera detections. The camera calibration and camera-to-BEV homography and its values were a teammate's work. I do not claim these or the detector.

## Technical approach

`transferPT()` inverts the camera-to-BEV homography and maps a cluster centre into camera pixels. `isInRange()` and `assignCls()` test whether the projected point is within a detection box and assign a class. `getBEVpts()` returns camera-pixel point/class pairs despite its name; `getBEVmap()` provides debug views.

The historical inputs are 640 × 480 camera pixels, 540 × 540 BEV pixels, cluster centres and `[cls, x, y, w, h]` camera boxes. This is a flat-ground homography approach, not a calibrated 3D LiDAR–camera extrinsic transform.

## Visual evidence

[![Inverse-homography projection of BEV cluster centres into a recorded camera image and bounding-box containment, with residual projection and class assignment limitations.](../../../assets/figures/05_p2_camera_lidar_association.png)](../../../assets/figures/05_p2_camera_lidar_association.png)

*2026 Python reconstruction on recorded 2023 sensor data; the original calibrated C++ module compiled but was not run. The association did not feed driving decisions.*

In the KF01 recorded-data reconstruction, a projected centre at (199, 302) is approximately 5 px below the box bottom (297.02) and remains unassigned. The camera and LiDAR samples are approximately associated in time, not hardware-synchronized; the recorded camera–LiDAR timestamp difference is about 244 ms. Only boxes attached to a recorded fusion object were recoverable, not the full YOLO detection list. The later recorded fusion output assigned a class; the reconstruction is not a replay of that exact recorded implementation. The 2026 original C++ compile passed, but the calibrated runtime remains unverified without the historical calibration values. A separate 2026 synthetic adapter exercised the preserved logic with a test-defined homography.

## Technical retrospective

- A later non-matching box can overwrite an earlier valid class assignment with 6 (no match). An empty box list or only containing boxes with out-of-range classes can leave `tmpV[0]` invalid; the normal sentinel path provides a non-empty non-matching box. A containing box outside classes 0–5 is skipped. The no-match value 6 is not a detector class in the six-class historical detector configuration.
- Inversion is repeated per centre; singularity handling is absent and coordinates are truncated.
- `getDistances()` compares camera pixels to a BEV ego point; the debug overlay also mixes coordinate systems.
- The association and distances are computed but not used for driving decisions; the nearest-associated-object selection and debug display calls are commented out. The active control uses the widest camera box instead.

The December 3 AI-assisted synthetic adapter confirmed that a later non-matching box resets an earlier match to class 6 (no match). An empty box list caused a segmentation fault in an isolated out-of-contract probe, also detected by ASan. The historical calibrated system was not run.

[![Synthetic BEV-to-camera association showing five projected points and how the final bounding box determines their class.](../../../assets/verification/association_last_box.png)](../../../assets/verification/association_last_box.png)

*2026 synthetic adapter characterization of the 2023 association excerpt. The homography is test-defined, not the 2023 calibration; this is code behaviour, not a recorded vehicle run.*

Data: [projected points](../../../docs/verification/extended-2026-12-03/VIZ_assoc_points.csv) · [boxes](../../../docs/verification/extended-2026-12-03/VIZ_assoc_boxes.csv) · [synthetic homography](../../../docs/verification/extended-2026-12-03/VIZ_assoc_homography.json).

Explicit coordinate contracts, valid homography checks and deterministic matching remain proposals, not completed repairs.

## Source availability

The original team-project author headers are retained. I independently implemented the association logic. The [header](include/ObjectDetectionSystem/AlignCamBEV.hpp) and [implementation excerpt](src/ObjectDetectionSystem/align_cam_bev.excerpt.cpp) are included; the teammate’s homography values are omitted. The excerpt is not a runnable calibrated module: `mH` is private and the omitted initialization would need an adaptation using a valid calibration. V05 shows a retrospective Python reconstruction; the additional chart shows separate synthetic adapter behaviour. Neither validates the calibrated vehicle runtime or measures its accuracy.

## Related engineering work

[LiDAR DBSCAN](../cluster-lidar-points/README.md) · [Actual driving decision path](../driving-control/README.md)

[Portfolio home](../../../README.md) / [P2 overview](../README.md)
