# AR video player — 2026 reproduction

[Portfolio home](../../../../README.md) / [AR overview](../README.md)

> **This is not the 2023 submission.** The 2023 program is [`../src/ar_video_player.cpp`](../src/ar_video_player.cpp)
> and is kept unchanged apart from account-name path redactions. This folder was written in 2026 with an AI coding assistant. It keeps the
> processing structure of the 2023 program and changes only its inputs and failure handling. Every change
> is listed in [`CHANGES.md`](CHANGES.md).

## Status (2026-12-02)

| Check | Result |
|---|---|
| C++ build (Debug) | **Passed**, no warnings. Local Docker container: Ubuntu 24.04, GCC 13.3, CMake 3.28, OpenCV 4.6.0. |
| `ctest` | **3 / 3 passed.** `ar_core_synthetic` ran all 14 checks (T00–T13) successfully; both command-line error tests passed. |
| C++ program on a 10-frame synthetic sequence | Expected result on every frame: 8 frames with the target accepted (largest corner error 0.37 px), 2 frames without it rejected. |
| Python reference check, synthetic data ([`tests/python_reference/`](tests/python_reference/)) | 15 / 15 cases passed with opencv-python 4.14.0 and NumPy 2.5.5 (2026-11-30). |
| Real camera, real reference image or video | Not run. No camera was used, and no 2023 assets are available. |

The Python reference check is not the C++ program. It repeats the logic of `src/ar_core.cpp` with the
same OpenCV calls and thresholds, on the same kind of generated images. It was written to fix the
expected outcome of each C++ test before a C++ toolchain was available. Both now agree on every
pass/fail outcome. Match and inlier counts differ slightly (for T06, 436 inliers in Python and 435 in
C++) because the two runs used different OpenCV builds (opencv-python 4.14.0 vs. OpenCV 4.6.0), so the
numbers are not a like-for-like comparison.

## What is kept from 2023

The following are unchanged:

- SIFT keypoints and descriptors; the reference is read as grayscale.
- Brute-force k-NN matching with k = 2 and L2 distance, followed by Lowe's ratio test with threshold 0.7.
- `findHomography` with RANSAC and a 3 px threshold, behind the acceptance gate: more than 4 matches, a
  non-empty `H` and more than 50 inliers.
- The two-stage homography: reference → frame (RANSAC), then overlay → projected quadrilateral
  (4-point).
- Compositing through a white canvas warped with the same transform as the overlay.
- On failure the frame is shown unchanged. The loop stops when the input or the overlay video ends, or
  when Esc is pressed.

## What changed

- **Inputs:**
  - the reference image and the overlay come from the command line;
  - the overlay can be a video or a still image;
  - the input is either `--camera <index>` or `--input <video or image sequence>`;
  - no camera is opened unless `--camera` is given.
- **Failure checks:**
  - a reference or frame without descriptors;
  - k-NN rows with fewer than two neighbours (the 2023 code read `m[1]` unconditionally);
  - an empty or non-finite homography;
  - a collapsed target quadrilateral;
  - images that cannot be read;
  - an output directory that cannot be written.
- **Headless runs:**
  - `--no-display` turns off the window;
  - `--output-dir` saves each composited frame as a PNG;
  - `--report` writes a per-frame CSV (status, keypoints, good matches, inliers);
  - `--max-frames` limits the run.
- **Structure:** the five 2023 functions live in `src/ar_core.cpp` without global state, so the tests can
  call them. `main.cpp` only handles input and output.

## Not changed on purpose

These would change the algorithm and are left as proposals only:

- other feature detectors;
- temporal tracking or homography smoothing;
- GPU acceleration or other performance work;
- an aspect-ratio policy for the overlay. The overlay is still stretched to the target, as in 2023.

## Build and test

```bash
cmake -S . -B build
cmake --build build
cd build && ctest --output-on-failure
```

Requirements: CMake ≥ 3.10, a C++14 compiler and OpenCV ≥ 4.4.

| Test | What it checks |
|---|---|
| `ar_core_synthetic` (`tests/test_ar_core.cpp`) | T00–T13 on generated images. Covers descriptors, the fewer-than-two-neighbours case, empty and featureless frames, a known perspective (corner error ≤ 2 px), a frame without the target, degenerate point sets, a collapsed quadrilateral, mask and overlay alignment (IoU ≥ 0.98), and end-to-end overlay coverage (≥ 95 %). |
| `cli_no_arguments`, `cli_missing_reference` | The program exits with an error instead of running. |

Example run on files of your own, with no window:

```bash
./build/ar_video_player_2026 --reference ref.png --overlay clip.mp4 \
    --input frames/frame_%03d.png --no-display --output-dir out --report out/report.csv
```

## Python reference check

```bash
python tests/python_reference/check_ar_pipeline.py <output_dir>   # needs numpy, opencv-python >= 4.4
```

Results from 2026-11-30 (synthetic images; not a 2023 run):

| Case | Result |
|---|---|
| T06: known perspective | Accepted. 453 ratio-test matches, 436 RANSAC inliers. Largest corner error 0.32 px. |
| T07: frame without the target | Rejected: 16 matches, 7 inliers, below the gate |
| T09, T10: identical or collinear points | `findHomography` returned no result. Rejected. |
| T12: mask vs. target quadrilateral | IoU 0.992. No overlay pixel outside the target, and no background pixel inside it. |
| S01: 10-frame sequence | Targets under 8 poses were all accepted, with corner error ≤ 2 px. The 2 frames without the target were rejected. |

All test images are drawn by the test code (random shapes from a fixed seed). No external images or
videos are used.

## Local C++ verification (2026-12-02)

The Docker build passed, CTest 3/3 passed, T00–T13 passed, and a ten-frame sequence had eight accepted targets and two expected rejections. The earlier Python reference results above are separate. See [C++ measurement record](../../../../docs/verification/ar/measurements.json) and [CTest XML](../../../../docs/verification/ar/ctest_junit.xml). The original historical AR program was not functionally rerun.

## Extended verification (2026-12-03)

The Docker rerun on unchanged sources reproduced CTest 3/3 and T00–T13 (14/14); the ten output frames matched the earlier run. The separate AI-assisted extended harness uses synthetic inputs only.

[![Ten synthetic input and output frames shown side by side; eight composited and two rejected.](../../../../assets/demos/ar_synthetic_sequence_2026.gif)](../../../../assets/demos/ar_synthetic_sequence_2026.gif)

*2026 C++ reproduction: 8 accepted/composited frames and 2 rejected frames left unchanged. This is not the historical 2023 recording.*

### Alignment under blur and occlusion

An inlier-count threshold alone does not guarantee accurate alignment. The synthetic sweep accepted frames with corner errors of 3.88 px at blur σ = 2 px and 5.55 px at 75% occlusion, despite more than 50 inliers. Spatial coverage and reprojection checks are possible improvements.

[![Measured corner errors of accepted frames for synthetic AR perturbations.](../../../../assets/verification/ar_corner_error_sweep.png)](../../../../assets/verification/ar_corner_error_sweep.png)

*Synthetic perturbation sweep; corner error is evaluated against the known target, not measured on the historical video.*

### Compositing mask boundary (XG05)

The mask should restrict compositing to the projected target quadrilateral. Warping a white overlay-sized image with bilinear interpolation creates non-zero pixels outside its boundary; `copyTo()` copies at those pixels. In the synthetic test, a 320 × 180 overlay spilled up to 3.16 px (a 2 × 2 stress case reached 285.03 px).

[![Measured mask spill versus overlay upscale factor and a magnified C++ output crop with the true target edge.](../../../../assets/verification/ar_mask_spill.png)](../../../../assets/verification/ar_mask_spill.png)

*Left: measured spill as upscaling increases. Right: actual C++ synthetic output crop; the aqua line marks the true target edge, dark pixels outside it illustrate the spill.*

A polygon-based `fillPoly()` mask eliminated measured spill in a temporary synthetic test copy and passed XG05. The proposal is not applied: both the historical source and the reproduction retain the original compositing method.

Data: [corner-error sweep](../../../../docs/verification/extended-2026-12-03/x_ar_sweeps.csv) · [mask spill](../../../../docs/verification/extended-2026-12-03/x_ar_spill_vs_scale.csv) · [proposed-mask measurements](../../../../docs/verification/extended-2026-12-03/proposed_polygon_x_ar_spill_vs_scale.csv).

[Portfolio home](../../../../README.md) / [AR overview](../README.md)
