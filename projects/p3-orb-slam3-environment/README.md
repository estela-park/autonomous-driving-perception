# P3 · Dockerized ORB-SLAM3

[Portfolio home](../../README.md)

**July 2023 · historical Docker environment · not rebuilt in 2026**

## Overview & my contribution

I constructed Docker environments for monocular ORB-SLAM3 V1.0, configured dependencies and viewer access, and investigated build and runtime issues. ORB-SLAM3 and its underlying algorithms are upstream work, not my implementation.

## Environment design

| Asset | Purpose |
|---|---|
| [Dockerfile](image_orb3/Dockerfile) | Ubuntu 18.04, OpenCV 3.2 with contrib, GTK/OpenGL, Eigen, Pangolin and Boost 1.80.0 |
| [woEasy_Dockerfile](image_orb3/woEasy_Dockerfile) | Variant intended for a build without easy_profiler; paired script not confirmed |
| [whEVODockerfile](image_orb3/whEVODockerfile) | Variant adding Python 2.7 pip and evo attempt |
| [Compose](image_orb3/settings/docker-compose.yml) | Historical build and volume configuration |

OpenCV 4.4 attempts had failed; the historical environment used 3.2 and a lowered version check in the working ORB-SLAM3 tree. Boost was built from source to resolve a serialization-library issue, and `make -j2` limited build resource use. The upstream-derived build scripts and tree remain excluded.

## Running

Historically the viewer was launched with host X11 forwarding. These commands were not rerun in 2026; see the [historical troubleshooting record](docs/TROUBLESHOOTING.md) for context. The broad `xhost +local:docker` grant permits local clients to access the display; use restricted authorization instead.

## Historical evidence

[![Dockerized ORB-SLAM3 environment, X11 BadValue log timeline and historical low-resolution viewer crop from a separate run.](../../assets/figures/08_p3_docker_orbslam3.png)](../../assets/figures/08_p3_docker_orbslam3.png)

*2023 Docker environment and X11 troubleshooting; a low-resolution viewer crop is from a separate execution. No 2026 rebuild or full-sequence validation.*

The 2023 KITTI sequence 00 log records vocabulary/settings loading, initial map creation, X11 `BadValue`, continued processing and Shutdown/save messages. The viewer crop is from a separate historical run and its original resolution is low. Neither proves a complete sequence, a saved trajectory file or trajectory accuracy. See [troubleshooting record](docs/TROUBLESHOOTING.md).

## Technical retrospective

- Dependency compatibility: ORB-SLAM3's OpenCV 4.4 requirement differs from the 3.2 image; source edits need upstream comparison. Pangolin is not pinned and Ubuntu 18.04 is historical.
- `whEVODockerfile` has a `pip install` line without `RUN`; static inspection predicts a parse failure. Some apt steps lack noninteractive confirmation.
- The compose context and relative mounts can resolve incorrectly; required source/build scripts are missing. X11 access was configured separately using the host X server. The historical broad `xhost` grant is not a safe default for a shared machine.

A future rebuild would pin dependencies, correct build contexts, review upstream edits and use a restricted display-access setup, then verify a complete sequence and trajectory. None was carried out in 2026.

## Source availability

The historical Dockerfiles and compose instructions are preserved with explanatory 2026 comments. This folder is not independently buildable. ORB-SLAM3 source and potentially derived scripts remain excluded pending upstream comparison and appropriate GPL handling. The later local Docker checks for other portfolio modules did not revalidate ORB-SLAM3.

## Related engineering work

[Semantic mapping research](../p4-deepjoint-semantic-slam/README.md)

[Portfolio home](../../README.md)
