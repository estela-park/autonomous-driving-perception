# 2026 Verification Records

[Portfolio home](../../README.md)

These selected records come from local Docker verification of preserved algorithms and separate AI-assisted wrappers/reproductions. Environment: Ubuntu 24.04, GCC 13.3, CMake 3.28, OpenCV 4.6.0; yaml-cpp 0.8 for DBSCAN. Synthetic inputs are not historical vehicle measurements. The baseline records are retained; a separate December 3, 2026 Docker rerun on unchanged executable sources and tests confirmed the baseline outcomes.

| Component | Result | Records |
|---|---|---|
| [DBSCAN](../../projects/p2-object-detection-sensor-fusion/cluster-lidar-points/README.md) | 16 functional cases + one visualization case, CTest 17/17 | [CSV](dbscan/dbscan_test_results.csv) · [JUnit](dbscan/ctest_junit.xml) · [scene](dbscan/synthetic_bev.json) |
| [AR reproduction](../../labs/computer-vision/ar-video-player/README.md) | CTest 3/3; internal checks 14/14; sequence 8 accepted + 2 expected rejections | [JUnit](ar/ctest_junit.xml) · [CLI](ar/cpp_cli_report.csv) · [sequence](ar/cpp_sequence_results.csv) · [measurements](ar/measurements.json) |
| [Image processing](../../labs/computer-vision/image-processing-exercises/README.md) | Subpixel 8/8; stretching 6/7; CTest 1/2 test programs | [JUnit](image-processing/ctest_junit.xml) · [subpixel](image-processing/subpixel_result.json) · [stretching](image-processing/stretch_result.json) |
| [RGB masking](../../projects/p2-object-detection-sensor-fusion/random-rgb-masking/README.md) | M01 passed: 10,000 changed target pixels, zero outside; two labels removed | [JSON](masking/masking_check.json) |

## Other status distinctions

- Original AR source: build passed; re-execution blocked by missing original media. Its 2023 demonstration was recovered separately.
- Camera–LiDAR association: original C++ compile passed; calibrated runtime not run. A separate 2026 synthetic adapter characterized the preserved functions, distinct from the recorded-data Python reconstruction.
- P1 and final vehicle node: not rebuilt or rerun in 2026. P3 ORB-SLAM3 not rebuilt. P4 design only.
- Python reference models are not equivalent to original C++ runtime; H05 is retained as a real failure.
- The DBSCAN source and test harness are included. The records report local Docker runs; the December 3 rerun did not change the source or test logic. No quantitative vehicle performance or model-accuracy claim follows from these checks.

## Extended Docker verification (2026-12-03)

The local rerun used the preserved executable sources and tests, which are byte-identical in this release. Debug, Release and ASan/UBSan builds reproduced the baseline outcomes (50 comparisons: 42 passes, 8 instances of the known H05 failure, zero regressions). No sanitizer reports occurred on in-contract executions; deliberate out-of-contract probes did produce reports. The extended AI-assisted harness is separate from the published baseline tests; the selected measurements below are evidence records, not a claim that the extended harness is distributed.

| Evidence | Selected results |
|---|---|
| DBSCAN timing | [Debug summary](extended-2026-12-03/x_dbscan_bench_debug_summary.csv) · [Release summary](extended-2026-12-03/x_dbscan_bench_release_summary.csv) · [Debug raw](extended-2026-12-03/x_dbscan_bench_debug_raw.csv) · [Release raw](extended-2026-12-03/x_dbscan_bench_release_raw.csv) |
| AR | [Acceptance cases](extended-2026-12-03/x_ar_gates.csv) · [corner sweep](extended-2026-12-03/x_ar_sweeps.csv) · [mask spill](extended-2026-12-03/x_ar_spill_vs_scale.csv) · [CLI report](extended-2026-12-03/cli_report.csv) · [true quads](extended-2026-12-03/true_quads.csv) · [CLI output comparison](extended-2026-12-03/ar_cli_output_verification.json) |
| AR proposed polygon mask (not applied) | [Temporary-copy gate checks](extended-2026-12-03/proposed_polygon_x_ar_gates.csv) · [spill measurements](extended-2026-12-03/proposed_polygon_x_ar_spill_vs_scale.csv) |
| Association (synthetic adapter) | [Test homography](extended-2026-12-03/VIZ_assoc_homography.json) · [boxes](extended-2026-12-03/VIZ_assoc_boxes.csv) · [projected points](extended-2026-12-03/VIZ_assoc_points.csv) · [projection grid](extended-2026-12-03/A16_grid_projection.csv) |
| Subpixel | [Position](extended-2026-12-03/x_subpixel_position_sweep.csv) · [blur](extended-2026-12-03/x_subpixel_sigma_sweep.csv) · [noise](extended-2026-12-03/x_subpixel_noise.csv) |
| Stretching | [Outlier fraction](extended-2026-12-03/x_stretch_outlier_fraction.csv) |

The `thumbnail` column in the AR corner sweep refers to intermediate test-harness images that are not included in this repository.

The AR XG05 boundary test is a newly observed failure of the retained mask method; the proposed fix was tested separately and is not applied. The AR inlier gate and association adapter limitations are described in their module READMEs. Historical AR live re-execution, calibrated association, P3 image build and GitHub rendering were not performed in the December 3 Docker run. No vehicle or model-performance claim is made.

[Portfolio home](../../README.md)
