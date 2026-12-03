# P1 · Lane Detection

[Portfolio home](../../README.md)

**ROS1 · Xycar · C++ / OpenCV · May 2023 · historical excerpt**

## Overview & my contribution

The team built a lane-keeping node on the course template; each member developed a detector variant. My `HoughTransformCustom1` treated painted lane marks as connected image objects before applying Hough processing. I wrote the full `selectLanes()` function, the left/right ROI split and connection to Hough processing in `getLanePosition()`, and the missing-side `-1` handling. A teammate later refactored the latter function, including the current `HoughLinesP` calls and the split of detector variants. Template drawing helpers, node, PID, filters and shared Hough constants are not claimed.

## Technical approach

1. Grayscale, Gaussian blur (sigma 1), ROI crop, and a white rectangle over the LiDAR area.
2. Inverted Otsu thresholding, morphological closing and connected-component statistics.
3. Reject objects under 800 pixels and marks between the LiDAR bounds; classify by bounding-box centre, area and edge positions. The original bands use 100–220 and 420–540 px, with separate rules for smaller objects.
4. Copy selected contours to distinct left/right masks and perform a Hough step per side.

## Visual evidence

[![Connected-component lane selection followed by HoughLinesP, with three reconstructed result panels and the adjusted Hough angle step.](../../assets/figures/02_p1_lane_detection.png)](../../assets/figures/02_p1_lane_detection.png)

*2026 Python reconstruction on 2023 driving frame 2363; the Hough angular resolution was adjusted from 180° to 1°.*

The three-panel output is a later Python reconstruction, not execution of the preserved C++ snapshot. The Hough angle resolution was changed from `CV_PI` (180°) to 1° for the reconstruction. The original code remains unchanged.

## Technical retrospective

The original code used fixed pixel thresholds, the last matching candidate for a side and no contour-empty guard. It also contained a `salectLanes` typo, overwritten missing-side assignments, macro qualification issues and an incorrect line-parameter formula that read segment endpoints as rho/theta. The original 180° Hough resolution was another limitation. I acknowledge the formula error; the competition used the team's alternative detector, not a verified successful run of my P1 variant.

The subsequent P2 rule-based detector evolved the object-selection approach; no measured accuracy improvement is claimed. The P1 → P2 connection is the detector, not `driveN()`.

## Source availability & verification

[select_lanes.excerpt.cpp](src/select_lanes.excerpt.cpp) preserves the original function (lines 89–195, with a 2026 header). Mixed-authorship `getLanePosition()` and the course template are excluded. The original C++ snapshot was not rebuilt in 2026 and the excerpt cannot compile independently. No lane-accuracy measurements are claimed.

## Related engineering work

[P2 lane detector](../p2-object-detection-sensor-fusion/lane-detector/README.md) · [Detailed lineage](../../docs/lineage-p1-to-p2.md)

[Portfolio home](../../README.md)
