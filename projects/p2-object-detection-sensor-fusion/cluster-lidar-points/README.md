# P2 · C++ LiDAR DBSCAN

[Portfolio home](../../../README.md) / [P2 overview](../README.md)

**Historical C++ implementation · source and 2026 tests included · synthetic verification completed**

## Overview & my contribution

I implemented the whole `ClusterLidarPoints` module to group 2D LiDAR points already projected onto the BEV image and return cluster centres. It uses OpenCV point types and yaml-cpp configuration, but no external clustering library.

## Technical approach

| Component | Implementation |
|---|---|
| `rangeQuery` | Euclidean distance, strict `< epsilon`; self included |
| `DBSCAN` | Undefined (0), noise (-1), positive cluster IDs; core threshold `minPts` |
| `setUnion` | Merge sorted neighbour lists for expansion; previously labelled points skipped |
| `calculateCenters` | Integer means of member points |

The historical snapshot uses epsilon = 20 BEV pixels and minPts = 4. At the projection scale of 200 px/m, this corresponds to about 0.10 m. A previously labelled noise point can become a border point without being expanded.

## Visual evidence

[![DBSCAN pipeline with recorded points, Python reconstruction, and C++ synthetic clusters and integer centres; 17 of 17 CTest cases passed.](../../../assets/figures/04_p2_dbscan.png)](../../../assets/figures/04_p2_dbscan.png)

*Recorded 2023 scan, 2026 Python reconstruction, and separate original C++ verification on synthetic points: 78 points, 5 clusters, 14 noise points; CTest 17/17.*

## Verification

The original module compiled in a local 2026 Docker container (GCC 13.3, C++17, OpenCV 4.6, yaml-cpp 0.8). Sixteen functional synthetic cases and one visualization test passed (CTest 17/17). Tests cover strict boundaries, duplicate points, noise relabelling, order-dependent border assignment, integer centres, chains and 2,000 points in 25 clusters. The displayed synthetic scene contains 78 points, five clusters and 14 noise points.

See [test results](../../../docs/verification/dbscan/dbscan_test_results.csv), [CTest XML](../../../docs/verification/dbscan/ctest_junit.xml) and [synthetic scene record](../../../docs/verification/dbscan/synthetic_bev.json).



The 2026-12-03 Docker rerun reproduced all 17 CTest results in Debug, Release and sanitizer builds. A separate AI-assisted benchmark measured `getCenters()` on 100–4,000 synthetic points (two warm-ups, five timed runs per size). The median at 4,000 points was 46.58 ms in Release and approximately 1,866 ms in Debug. Absolute timings varied between benchmark sessions on the same machine, while the scaling trend remained similar. The trend is consistent with repeated brute-force neighbour searches; it is not a vehicle-latency measurement.

[![Log-log DBSCAN timing by input count for Debug and Release builds.](../../../assets/verification/dbscan_scaling.png)](../../../assets/verification/dbscan_scaling.png)

*Synthetic Docker benchmark (2026-12-03); container CPU timings, not vehicle performance.*

Data: [Debug summary](../../../docs/verification/extended-2026-12-03/x_dbscan_bench_debug_summary.csv) · [Release summary](../../../docs/verification/extended-2026-12-03/x_dbscan_bench_release_summary.csv).

## Technical retrospective

A single brute-force query costs O(N); repeated queries can contribute O(N²) distance evaluations, not a complete bound on all set-merge work. Centre computation scans the points for each cluster. Integer division truncates centres before `+ 0.5f`; the extended tests also confirmed negative-coordinate rounding bias and signed accumulation overflow for an intentionally out-of-contract large-coordinate input; coincident BEV pixels count separately. Border assignment can depend on input order. Spatial indexing and explicit rounding and border policies are possible future improvements, not historical features. No vehicle latency or clustering accuracy was measured.

## Source availability

The original team-project author headers are retained. I independently designed and implemented the clustering module. The [2023 implementation](src/ObjectDetectionSystem/ClusterLidarPoints.cpp) and [header](include/ObjectDetectionSystem/ClusterLidarPoints.hpp) are included without changes, together with the separate AI-assisted [2026 test harness](test-2026/CMakeLists.txt).

To build and run the synthetic tests from this module directory, install a C++17 compiler, CMake 3.16+, the OpenCV development package (including core, imgproc and imgcodecs) and yaml-cpp:

```sh
cmake -S test-2026 -B build
cmake --build build
(cd build && ctest --output-on-failure)
```

These commands use the preserved harness. The 2026-12-03 Docker rerun used the same executable sources and tests; the additional benchmark was produced by a separate AI-assisted validation harness.

## Related engineering work

[Camera–LiDAR association](../camera-lidar-association/README.md) · [Verification index](../../../docs/verification/README.md)

[Portfolio home](../../../README.md) / [P2 overview](../README.md)
