# Image-processing test harness (2026)

[Portfolio home](../../../../README.md) / [Image processing overview](../README.md)

> Written in 2026 with an AI coding assistant. **Not 2023 code.** The two 2023 excerpts it tests are
> left byte-for-byte unchanged in `../subpixel-edge-detection/src/` and `../percentile-stretching/src/`.
> No course-provided code was copied: the helpers the excerpts need were written anew for this harness.

## How the 2023 lines are compiled unchanged

The excerpts are fragments of course assignments, so they cannot compile on their own. Each one is
pasted into a 2026 wrapper by the preprocessor:

| Wrapper | 2023 excerpt | What the wrapper supplies |
|---|---|---|
| [`src/subpixel_block_2023.cpp`](src/subpixel_block_2023.cpp) | `subpixel_interpolation.excerpt.cpp` (block, lines 90–111) | a function body with the names the block uses: `roi`, `maxloc`, `minloc`, `maxv`, `minv`, `y2`, `pts`, and `using namespace cv` |
| [`src/stretching_block_2023.cpp`](src/stretching_block_2023.cpp) | `histogram_stretching_mod.excerpt.cpp` (function, lines 49–82) | a new `calcGrayHist()` (256 counts as `float`), `using` directives, and capture of the `gmin`/`gmax` line the function prints |

The excerpts' own 2026 header comments come along with them. They are comments only.

## Tests

Some checks are marked *characterization*. They record what the unguarded 2023 code does in an edge case,
not what it should do.

**Sub-pixel block** ([`tests/test_subpixel.cpp`](tests/test_subpixel.cpp))

| ID | Case |
|---|---|
| S01 | A parabola sampled at integer positions: the vertex (10.3 and 30.7) is recovered to within 10⁻³ px |
| S02 | Symmetric neighbours: the integer position is kept |
| S03 | A Gaussian-blurred step at 60.4 / 140.6 px → blur → Sobel → `minMaxLoc` → block: error < 0.1 px |
| S04 | *Characterization:* a flat neighbourhood passed in directly gives NaN (0/0) |
| S05 | *Characterization:* a near-flat float peak rounds the denominator to zero, giving an infinite position (x86-64 float arithmetic) |
| S06 | An extremum in column 0 is caught by the harness guard before the block reads `roi(-1)` |
| S07 | For extrema from `minMaxLoc`, the offset stays within 0.5 px (1000 random rows) |
| S08 | Bias sweep: the edge is moved over 101 sub-pixel positions, maximum error < 0.05 px |

**Percentile stretching** ([`tests/test_stretching.cpp`](tests/test_stretching.cpp))

| ID | Case |
|---|---|
| H01 | Levels 100–150 are stretched to 0–255, and the mapping is monotonic |
| H02 | 0.5 % outliers at 0 and 255 are ignored (`gmin` ≥ 100, `gmax` ≤ 150) |
| H03 | *Characterization:* exactly 1 % at level 0 reaches the threshold, so `gmin` = 0 |
| H04 | *Characterization:* a constant image gives `gmin` = `gmax`, a division by zero. The output is recorded. |
| H05 | An empty image does not throw and gives an empty result |
| H06 | *Characterization:* under 100 pixels, `ratio` = 0 and the image is returned unchanged |
| H07 | *Characterization:* for an all-255 image the `gmin` loop, which stops at 254, keeps its default of 0 |

## Status (2026-12-02)

| Check | Result |
|---|---|
| C++ build (Debug) | **Passed**, no warnings. Local Docker container: Ubuntu 24.04, GCC 13.3, CMake 3.28, OpenCV 4.6.0. |
| `ctest` | **1 of 2 test programs passed.** `subpixel_2023_block`: S01–S08 all passed. `stretching_2023_function`: H01–H04 and H06–H07 passed, **H05 failed**. |
| Python model ([`python_reference/check_blocks.py`](python_reference/check_blocks.py)) | 15 / 15 cases passed with opencv-python 4.14.0 and NumPy 2.5.5 (2026-11-30). |

**H05 (failed).** For an empty image, the 2023 function throws an OpenCV exception
(`Matrix operand is an empty matrix`) from its matrix expression. The test expected an empty result,
an assumption taken from the Python model. The 2023 code and the test were left as they are, so this
is reported as a failure, not hidden. It records a real limit of the 2023 function.

**H04 (confirmed).** For a constant image (`gmin` = `gmax` = 128) the division by zero gives an output
image that is all 0 (black). This matches the Python model's assumption.

Measured in C++ (synthetic data):

- S03: 0.013 px error at a 0.4 px offset;
- S08: largest error 0.017 px over 101 positions.

The Python model gave the same two values.

## Build and test

```bash
cmake -S . -B build
cmake --build build
cd build && ctest --output-on-failure
```

Requirements: CMake ≥ 3.10, a C++14 compiler and OpenCV (core and imgproc).

See the [verification index](../../../../docs/verification/README.md) for the selected C++ records. The Python reference and C++ checks are separate; H05 remains a failed check.

[Portfolio home](../../../../README.md) / [Image processing overview](../README.md)
