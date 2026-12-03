# Image Processing Exercises — C++ / OpenCV

[Portfolio home](../../../README.md) / [Labs](../../README.md)

**May 2023 · historical algorithm excerpts · 2026 AI-assisted test harness**

## Overview & my contributions

Two course assignments focused on sub-pixel edge refinement and contrast stretching. I wrote the three-point interpolation block and `histogram_stretching_mod()`; the surrounding course program, profile extraction, drawing and lecture histogram function are not claimed.

| Exercise | Implementation |
|---|---|
| [Sub-pixel edge detection](subpixel-edge-detection/README.md) | Three-point parabolic interpolation near the strongest rising and falling edge |
| [Percentile stretching](percentile-stretching/README.md) | Contrast scaling between the 1% and 99% cumulative-intensity points |

## Visual evidence

[![Subpixel edge interpolation charts and percentile stretching before-and-after histograms, with 8 of 8 and 6 of 7 checks and the retained H05 failure.](../../../assets/figures/11_image_processing.png)](../../../assets/figures/11_image_processing.png)

*Original 2023 algorithm blocks compiled through a 2026 C++ harness on synthetic inputs: subpixel 8/8; stretching 6/7, including the documented H05 empty-input exception.*

## Verification

The [2026 harness](harness-2026/README.md) compiles the historical blocks unchanged in wrapper functions, with a new stand-in for `calcGrayHist()`. Local Docker build passed (GCC 13.3, OpenCV 4.6.0). Internal checks: subpixel 8/8, stretching 6/7. CTest reports 1/2 test programs passed because the stretching program contains H05. S03 error is about 0.013 px; S08 maximum error is about 0.017 px across 101 positions.

See [CTest record](../../../docs/verification/image-processing/ctest_junit.xml), [subpixel result](../../../docs/verification/image-processing/subpixel_result.json) and [stretching result](../../../docs/verification/image-processing/stretch_result.json).

## Technical retrospective

**H05 — empty input.** A Python reference model had returned an empty result; the actual C++ historical block threw `cv::Exception` ("Matrix operand is an empty matrix"). This was a failed test, not an expected pass. The Python model and C++ run are separate implementations and environments (Python OpenCV 4.14 vs C++ OpenCV 4.6); the model is not a substitute for runtime verification of the original code. The original block and failing test remain unchanged. An explicit `src.empty()` guard and a documented input/output contract are proposed, not implemented fixes.

**Other boundaries.** H04 gives an all-zero result for a constant image in this environment because the contrast interval is zero. The subpixel formula can produce non-finite values for flat or near-flat samples, and the harness guards out-of-range neighbours. These characterization cases explain observed behaviour, not desired production behaviour.

## Source availability

The two 2023 excerpts are not standalone. The separate AI-assisted 2026 harness and tests are included. No course test images or surrounding template code are included.

## Related engineering work

[AR video overlay](../ar-video-player/README.md) · [Verification index](../../../docs/verification/README.md)

[Portfolio home](../../../README.md) / [Labs](../../README.md)
