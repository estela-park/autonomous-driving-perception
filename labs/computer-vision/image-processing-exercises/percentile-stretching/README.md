# Percentile contrast stretching (excerpt)

[Portfolio home](../../../../README.md) / [Image processing overview](../README.md)

Course assignment, May 2023 (committed 2023-05-12).

Plain min–max stretching is pulled off by a few very dark or very bright pixels. This version uses a cumulative 1 % threshold at each histogram end to choose the stretching range. Outliers below that threshold can be excluded; those at the threshold are retained.

**Excerpt:** [`src/histogram_stretching_mod.excerpt.cpp`](src/histogram_stretching_mod.excerpt.cpp), the
function `histogram_stretching_mod()` (original lines 49–82), unchanged. Not standalone.

## Method

1. Take the 256-bin grayscale histogram from `calcGrayHist()` (lecture code, not included).
2. Set `ratio` to 1 % of the pixel count.
3. Walk up from intensity 0 and accumulate counts. The first level where the sum reaches `ratio` is
   `gmin`.
4. Walk down from 255 in the same way to find `gmax`.
5. `dst = (src - gmin) / (gmax - gmin) * 255`. OpenCV saturates the result to the 8-bit range.

## Not included

- `calcGrayHist()`. It is the lecture's histogram function; only its return type was changed to
  `std::vector<float>`.
- `main()`, which loads a test image and shows the result.
- The 2023 test image.

## Test harness (2026)

[`../harness-2026/`](../harness-2026/) compiles this function unchanged. It adds a newly written
`calcGrayHist()` and captures the `gmin`/`gmax` line that the function prints.
[`../harness-2026/tests/test_stretching.cpp`](../harness-2026/tests/test_stretching.cpp) has seven
synthetic cases (H01–H07).

- **C++ build and tests (2026-12-02):** six of seven passed. H05 failed: for an empty image the
  function throws an OpenCV exception instead of returning an empty result (see below).
- **Python model (2026-11-30):** all seven passed. A 100–150 range is stretched to 0–255, and 0.5 %
  outliers at either end are ignored.

## Extended verification (2026-12-03)

For 10,000 synthetic pixels, 99 dark outliers were excluded (`gmin = 100`), while 100 dark outliers reached the 1% threshold and were included (`gmin = 0`). The rerun also reproduced the known H05 empty-input exception.

[![Measured gmin and gmax around the 1 percent outlier threshold for dark and bright outliers.](../../../../assets/verification/stretching_outlier_threshold.png)](../../../../assets/verification/stretching_outlier_threshold.png)

*In this synthetic 10,000-pixel case, outliers are excluded from the stretching range below the 1% threshold and included at or above it.*

Data: [outlier-count sweep](../../../../docs/verification/extended-2026-12-03/x_stretch_outlier_fraction.csv).

## Limits (kept as in 2023)

- The 1 % cut-off is fixed, and the comparison is `>=`. Outliers that make up exactly 1 % at an end are
  therefore *not* excluded.
- `ratio = int(N · 0.01)` is 0 for images under 100 pixels. Then `gmin = 0` and `gmax = 255`, and the
  image is not stretched.
- There is no guard for `gmax == gmin`. A constant image divides by zero inside the OpenCV matrix
  expression; with OpenCV 4.6 the output image is all 0 (black).
- There is no check for an empty image. With OpenCV 4.6 the matrix expression then throws
  `cv::Exception` (`Matrix operand is an empty matrix`).
- The cumulative sum is an `int` fed with `float` counts. The `gmin` loop stops at level 254, so an
  all-255 image keeps the default `gmin = 0`.
- The function prints `gmin` and `gmax` to standard output.

[Portfolio home](../../../../README.md) / [Image processing overview](../README.md)
