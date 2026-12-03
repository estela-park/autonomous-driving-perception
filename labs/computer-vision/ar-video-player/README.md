# AR Video Player — C++ / OpenCV

[Portfolio home](../../../README.md) / [Labs](../../README.md)

**May 2023 · historical live demonstration · separate AI-assisted 2026 reproduction**

## Overview

A planar AR application that detects a known reference image in webcam frames and warps video content into the detected quadrilateral. I designed and integrated the pipeline using OpenCV's feature, matching, geometry and compositing APIs.

## Historical live demonstration

[![Historical AR overlay demonstration excerpt: video follows the moving phone screen.](../../../assets/demos/ar_demo_2023_readme.gif)](../../../assets/demos/ar_demo_2023_readme.gif)

*Excerpt (00:03.2–00:10.7) from the original 2023 recording, downsampled to 384 px and 6 fps. The original recording includes approximately three seconds of intermittent blank output; the cause was not established.*

The recovered original recording shows the application running with my laptop camera and a moving target. It establishes historical demonstration, not perfect tracking or measured throughput. The original reference and overlay input files required by the historical source have not been recovered; the recording itself is not those inputs.

## My contributions & technical approach

| My pipeline logic | OpenCV operations used |
|---|---|
| Compute reference descriptors once; filter frame matches using ratio 0.7 | SIFT, `BFMatcher::knnMatch` (k=2, L2) |
| Accept homography only with >4 matches, non-empty H and >50 inliers | `findHomography` (RANSAC, 3 px) |
| Project reference corners and map overlay corners onto that quadrilateral | `perspectiveTransform`, `getPerspectiveTransform` |
| Warp a white mask with the same second transform, composite accepted frames | `warpPerspective`, `copyTo` |

The five historical functions are `compute_ref`, `match_desc`, `validateMatch`, `calcHomography` and `generateMask`. I developed the pipeline and application; the underlying algorithms are library calls. A mask-generation prototype preceded the player ([development notes](docs/development-notes.md)). I recall no shared starter code; the original assignment distribution was not recovered for comparison.

## Technical pipeline and verification

[![Three historical AR video overlay frames and a separate AI-assisted C++ reproduction with SIFT, matching, homography, warp, mask and synthetic verification results.](../../../assets/figures/10_ar_video_overlay.png)](../../../assets/figures/10_ar_video_overlay.png)

*Demonstrated in 2023, with a separate AI-assisted C++ reproduction verified on synthetic inputs in 2026. Original source rebuilt but functional re-execution was blocked by missing historical inputs.*

| Evidence | Status |
|---|---|
| 2023 live demonstration | Recovered recording |
| Original C++ source, 2026 | Build passed; functional re-execution blocked by missing inputs |
| Separate 2026 C++ reproduction | CTest 3/3, internal checks 14/14, 10/10 sequence frames behaved as expected (8 accepted, 2 rejected) |

The specific synthetic perspective scene has 452 good matches, 435 inliers, maximum corner error 0.298 px and mask IoU 0.987. These are synthetic-scene measurements, not results from the historical video. See [measurements](../../../docs/verification/ar/measurements.json), [CTest](../../../docs/verification/ar/ctest_junit.xml) and [sequence results](../../../docs/verification/ar/cpp_sequence_results.csv).

## Build and verification paths

The separate [AI-assisted reproduction](reproduction-2026/README.md) keeps the original algorithm and thresholds while adding CLI inputs, headless output and validation. It requires CMake 3.10+, C++14 and OpenCV 4.4+. The 2026 checks used OpenCV 4.6.0.

The historical source was built with a 2026 CMake wrapper; the original hard-coded inputs were unavailable and the run exited at the image check.

## Technical retrospective

The original implementation can read a missing second k-NN neighbour out of range; the reproduction adds guards and removes hard-coded input paths. Original per-frame SIFT processing lacks temporal tracking, the overlay stretches to the target's shape, and playback advances once per camera frame. The recovered recording has intermittent blank output for approximately three seconds; the cause is not established. Frame rate was not measured. Temporal smoothing, aspect-ratio policy and performance work remain future improvements.

The December 3 synthetic rerun of the separate reproduction also exposed limits of the original compositing mask under heavy upscaling and of the inlier-count acceptance criterion under blur or occlusion. See [extended verification and visual evidence](reproduction-2026/README.md#extended-verification-2026-12-03). The original and reproduced algorithms remain unchanged.

## Source availability

The [preserved historical file](src/ar_video_player.cpp) has only account-name path redactions. The 2026 reproduction is AI-assisted and separate; its checks are not historical results. The original reference image and overlay input video are not distributed.

## Related engineering work

[Image processing exercises](../image-processing-exercises/README.md) · [Verification index](../../../docs/verification/README.md)

[Portfolio home](../../../README.md) / [Labs](../../README.md)
