# Visual Evidence & Provenance

[Portfolio home](../README.md)

Figures are retrospective portfolio illustrations, not a single experiment. Original historical media, raw SVGs, generation files, layout alternatives and private evidence are retained outside the repository. Public PNGs and the short GIF use the approved visual exports; no underlying execution result is generated for display.

| Asset | Project | Evidence and limitation |
|---|---|---|
| V01 · [P2 system architecture](figures/01_p2_system_architecture.png) | [Context](../projects/p2-object-detection-sensor-fusion/README.md) | Retrospective 2026 diagram of final 2023 paths; association not used for control. |
| V02 · [Lane detection](figures/02_p1_lane_detection.png) | [Context](../projects/p1-lane-detection/README.md) | Python reconstruction on recorded 2023 frame 2363; Hough step 180° → 1°. |
| V03 · [Driving control](figures/03_p2_driving_control.png) | [Context](../projects/p2-object-detection-sensor-fusion/driving-control/README.md) | Final-code comparison and actual stop/green/departure frames; not full-course proof. |
| V04 · [DBSCAN](figures/04_p2_dbscan.png) | [Context](../projects/p2-object-detection-sensor-fusion/cluster-lidar-points/README.md) | Recorded scan, Python reconstruction and separate 2026 original C++ synthetic check. |
| V05 · [Camera–LiDAR association](figures/05_p2_camera_lidar_association.png) | [Context](../projects/p2-object-detection-sensor-fusion/camera-lidar-association/README.md) | Recorded-data reconstruction with ~5 px residual; original calibrated C++ runtime not run. Separate synthetic adapter evidence is listed below. |
| V06 · [Annotation workflow](figures/06_p2_annotation_loop.png) | [Context](../projects/p2-object-detection-sensor-fusion/auto-labeling/README.md) | 2023 task, likely April 2024 screenshot capture; sanitized crops; individual annotation provenance unknown. |
| V07 · [RGB masking](figures/07_p2_random_rgb_masking.png) | [Context](../projects/p2-object-detection-sensor-fusion/random-rgb-masking/README.md) | Original Python script executed on generated data in 2026. |
| V08 · [ORB-SLAM3](figures/08_p3_docker_orbslam3.png) | [Context](../projects/p3-orb-slam3-environment/README.md) | Historical log and low-resolution viewer crop from separate runs; no 2026 rebuild. |
| V09 · [Semantic mapping](figures/09_p4_semantic_mapping.png) | [Context](../projects/p4-deepjoint-semantic-slam/README.md) | Conceptual design; no implemented output. |
| V10 · [AR video overlay](figures/10_ar_video_overlay.png) | [Context](../labs/computer-vision/ar-video-player/README.md) | 2023 demonstration and separate AI-assisted 2026 synthetic verification. |
| V11 · [Image processing](figures/11_image_processing.png) | [Context](../labs/computer-vision/image-processing-exercises/README.md) | Original blocks tested through a separate 2026 harness; H05 failure retained. |
| GIF · [AR demonstration excerpt](demos/ar_demo_2023_readme.gif) | [Context](../labs/computer-vision/ar-video-player/README.md) | Selected continuous excerpt 3.2–10.7 s, 384 px/6 fps; full recording includes intermittent blank output. |
| GIF · [Traffic-light stop-and-go banner](demos/00_hero_traffic_light_stop_and_go_v3.gif) ([MP4](demos/00_hero_traffic_light_stop_and_go_v3.mp4)) | [Context](../projects/p2-object-detection-sensor-fusion/driving-control/README.md) | Same 2023 course recording and scene as the V03 frames, excerpt 05:34.4–05:42.6; cropped to keep people out of frame and re-encoded without source metadata. The side panel was added in 2026. One green-light frame is held about 1.3 s, so the clip is not real time and is not response-time or full-lap evidence. |

Purple indicates my implementation/design; gray indicates team, template or library components; teal indicates data/results. Colours in historical source screenshots retain their original meaning. V06 embeds sanitized derivatives, not unredacted originals. The original AR input media are not distributed.

## Extended verification visuals (2026-12-03)

These seven supplemental assets are plots and output from the separate AI-assisted Docker verification on unchanged code with synthetic inputs. They do not replace the historical figures or the 2023 AR recording. The selected source CSV/JSON records are linked in the [verification index](../docs/verification/README.md#extended-docker-verification-2026-12-03).

| Asset | Evidence |
|---|---|
| [DBSCAN scaling](verification/dbscan_scaling.png) | Synthetic timing, Debug vs Release |
| [AR corner-error sweep](verification/ar_corner_error_sweep.png) | Alignment under synthetic perturbations |
| [AR mask spill](verification/ar_mask_spill.png) | XG05 boundary finding, actual C++ output crop |
| [Subpixel error](verification/subpixel_error_sweep.png) | Position, blur and noise sweeps |
| [Stretching outlier threshold](verification/stretching_outlier_threshold.png) | Below 1% outliers excluded; at threshold included for the 10,000-pixel test |
| [Association last-box behaviour](verification/association_last_box.png) | Synthetic homography, not historical calibration |
| [AR synthetic sequence GIF](demos/ar_synthetic_sequence_2026.gif) | 2026 C++ reproduction: 8 accepted, 2 rejected |

The [historical role diagram](../docs/architecture/README.md) uses a white-background display copy of the transparent 2024 diagram; its content is not redrawn.

[Portfolio home](../README.md)
