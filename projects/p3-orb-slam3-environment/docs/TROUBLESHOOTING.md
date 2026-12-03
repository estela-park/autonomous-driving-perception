# ORB-SLAM3 in Docker: build and run troubleshooting notes (2023-07)

> Rewritten in 2026 from my personal build log (July 2023). The raw log is not published.
> Quotes from external answers, course instructions, host paths and account details were removed;
> where an outside source shaped a fix, it is paraphrased.
> Nothing here was rebuilt or re-run in 2026.
> `build.sh` and `ORB_SLAM3/woEasy_build.sh` are not included in this repository yet: they may be derived
> from the upstream ORB-SLAM3 build script and are held until they are compared with it. Where this page
> mentions them, it describes the 2023 files. The Dockerfiles are in [`../image_orb3/`](../image_orb3/).

**Target environment:** Ubuntu 18.04 base image, OpenCV 3.2.0 (with contrib, GTK), Pangolin (unpinned clone), Boost 1.80.0 (built from source), Eigen (`libeigen3-dev`), ORB-SLAM3 V1.0, optional easy_profiler and evo.

**Status labels**
- *Resolved in the scripts*: the fix is visible in the Dockerfile or build script.
- *Code change (unconfirmed)*: the fix touched ORB-SLAM3 files. The edits are present in my working copy, but they have not been diffed against upstream yet.
- *Observed, not resolved*: the log shows the problem and no complete fix.

---

## 1. Build-time errors

### 1.1 `boost/serialization/serialization.hpp: No such file or directory` (DBoW2)

- **Error:** `Thirdparty/DBoW2/DBoW2/BowVector.h` failed to compile while building `System.cc`. The Boost serialization header was not found.
- **Cause:** The plain `ubuntu:18.04` image has no Boost.
- **Resolution:** The Dockerfile downloads Boost 1.80.0 and builds it from source (`bootstrap.sh`, `b2`, `b2 install`), which installs to `/usr/local`. The include directory `/usr/local/include` was also added to the DBoW2 `CMakeLists.txt`.
- **Status:** Resolved in the scripts. The DBoW2 `CMakeLists.txt` edit is a code change (unconfirmed).

### 1.2 Eigen headers not found (`#include <Eigen/Core>`)

- **Error:** The `System.cc` object target failed because the Eigen headers could not be included.
- **Cause:** `libeigen3-dev` installs the headers under an `eigen3/` prefix, and the include path was not set up for the bare `<Eigen/...>` form.
- **Resolution:** The includes were rewritten to `<eigen3/Eigen/...>`. My log says 19 files were changed. In the working copy, 19 headers across `include/`, `Thirdparty/g2o` and `Thirdparty/Sophus` use this form and share the same edit time.
- **Status:** Code change (unconfirmed).
- *2026 note:* Adding the Eigen include directory in CMake would have avoided touching 19 files.

### 1.3 `openssl/md5.h: No such file or directory`

- **Error:** `src/System.cc` failed at its `openssl/md5.h` include.
- **Cause:** The OpenSSL development headers were missing.
- **Resolution:** Install `libssl-dev`.
- **Status:** Resolved in the scripts.

### 1.4 `ld: cannot find -lboost_serialization`

- **Error:** Linking `libORB_SLAM3.so` failed because the Boost serialization library was not found.
- **Cause:** At first, the Boost headers and libraries were not where CMake and the linker were looking. One attempt installed them so that the libraries sat in `/usr/local/lib` but the headers did not appear under `/usr/local/include`.
- **Resolution:** I tried adding include and library directories in the ORB-SLAM3 and DBoW2 CMake files. The final Dockerfile builds and installs Boost 1.80.0 from source and then lists `/usr/local/lib` and `/usr/local/include` as a check. In the log, `libboost_*` 1.80.0 libraries then appear under `/usr/local/lib`.
- **Status:** Resolved in the scripts.

### 1.5 g2o / ORB-SLAM3 build stopping at `Makefile:83: recipe for target 'all' failed`

- **Error:** The build stopped while compiling the third-party and ORB-SLAM3 sources.
- **Cause (likely):** Some headers use POSIX calls such as `usleep` without including `<unistd.h>`. Newer toolchains no longer pull it in indirectly.
- **Resolution:** Added `#include <unistd.h>` to `LocalMapping.h`, `LoopClosing.h`, `System.h`, `Tracking.h` and `Viewer.h`.
- **Status:** Code change (unconfirmed).

### 1.6 Out-of-memory risk with fully parallel builds

- **Symptom:** A fully parallel `make -j` is heavy for a container build.
- **Resolution:** The build scripts and Dockerfiles use `make -j2`.
- **Status:** Resolved in the scripts.

### 1.7 `OpenCV > 4.4 not found` (CMake)

- **Error:** CMake stopped because ORB-SLAM3 V1.0 asks for OpenCV 4.4 or newer.
- **Cause:** The image builds OpenCV 3.2.0.
- **What was tried:** I tried OpenCV 4.4.0 in three different ways. Each time the OpenCV config path was not picked up, and the program raised an OpenCV exception at run time.
- **Resolution:** Went back to OpenCV 3.2.0 and changed the ORB-SLAM3 `CMakeLists.txt` to `find_package(OpenCV 3.2)`.
- **Status:** Code change (unconfirmed).

---

## 2. Running the viewer inside the container

### 2.1 No display for the Pangolin / OpenCV windows

- **Cause:** The container has no X server of its own.
- **Resolution:** Share the host X server with the container:
  - on the host: `xhost +local:docker`
  - start the container with the `DISPLAY` variable and the X11 socket mounted: `docker run -ti -e DISPLAY -v /tmp/.X11-unix:/tmp/.X11-unix <image> /bin/bash`
- **Status:** Done with `docker run` options. The `docker-compose.yml` does not set `DISPLAY` or mount the socket.
- *2026 note:* `xhost +local:docker` lets every local client use the X server. The name after `local:` is ignored. Prefer `xhost +SI:localuser:<user>`, or revoke the grant afterwards with `xhost -local:`. See the X11 caution in [`../README.md`](../README.md#running).

### 2.2 libGL driver errors (`MESA-LOADER`, `failed to load driver: i915 / i965`, `/dev/dri/card0` missing)

- **Cause (likely):** No GPU device was passed into the container, so Mesa fell back to an available framebuffer. The log warns that visual artifacts may appear.
- **What was done:** The Dockerfile installs `mesa-utils`, `libgl1-mesa-dri`, `libgtkgl2.0-dev` and `libgtkglext1-dev`.
- **Status:** Observed, not resolved. The warnings remain in the log.

### 2.3 OpenCV `cvNamedWindow`: "The function is not implemented. Rebuild the library with … GTK+ 2.x"

- **Cause:** OpenCV had been built without GUI (GTK) support.
- **Resolution:** Install `libgtk2.0-dev` before building OpenCV and before `build.sh`, and build OpenCV with `-DWITH_GTK=ON` (OpenGL on, Qt off).
- **Status:** Resolved in the scripts.

### 2.4 X Window `BadValue` on the "ORB-SLAM3: Current Frame" window

- **Error:** An X `BadValue` error appeared when the current-frame window was created.
- **What the log shows next:** Processing continued after the error (section 4).
- **Status:** Observed, not resolved.

---

## 3. easy_profiler integration (timing instrumentation)

| Step | Problem | What was done | Status |
|---|---|---|---|
| CMake helper | `include(cmake_files/find_easy_profiler)` could not be found | Commented out the include and called `find_package(easy_profiler … HINTS Thirdparty/easy_profiler/install/lib/cmake/easy_profiler)` directly in `CMakeLists.txt`; linked the library | Code change (unconfirmed) |
| easy_profiler GUI | `Qt5Widgets` not found | Built easy_profiler without its GUI; the GUI is not needed to record blocks | Accepted |
| Header | `easy/profiler.h: No such file or directory` from `System.h` | Built and installed easy_profiler into `Thirdparty/easy_profiler/install`, added the include directory, and copied `libeasy_profiler.so` to the system library directory (`build.sh`) | Resolved in the scripts |
| Instrumentation | — | `EASY_PROFILER_ENABLE` and two `EASY_BLOCK`s ("ActiveMap", "MPTracker") in `System::TrackMonocular` | Code change (unconfirmed) |

No `.prof` output file or timing result was found. No profiling result is claimed.

---

## 4. Monocular run on KITTI odometry sequence 00

Command (inside the container, from the `Examples` folder):

```bash
./Monocular/mono_kitti ../Vocabulary/ORBvoc.txt ./Monocular/KITTI00-02.yaml ../data/00
```

What the log shows:

1. The settings were loaded: pinhole camera, fx = 718.856, 1241 × 376, 2000 ORB features.
2. The vocabulary was loaded and the atlas initialised. The sequence has 4541 images.
3. The viewer started, and a new map was created with 414 points.
4. The X `BadValue` error from 2.4 appeared, and processing continued.
5. At shutdown the log reports a median tracking time of 0.0390 s and a mean of 0.0408 s per frame, and a message that the keyframe trajectory is being saved.

Limits:
- The number of processed frames is not in the log, so this is **not** evidence that the full sequence was tracked.
- The saved trajectory file was not found in the working copy.
- No accuracy evaluation was done.

Temporary `cout` trace lines (for example `src/System.cc/414 inside TrackMonocular`) appear both in this log and in the working copy of `System::TrackMonocular` and `mono_kitti.cc`. They were used to trace where execution stopped. Like the other ORB-SLAM3 edits, they are not upstream-diffed yet.

---

## 5. Trajectory evaluation with evo (not completed)

- **Plan:** Install pip for Python 2.7 and `evo==1.12.0` in the image, then compare the estimated trajectory with the KITTI ground truth.
- **What exists:** The install commands, run by hand in a container. A Dockerfile variant (`whEVODockerfile`) adds them, but its `pip install evo==1.12.0` line has no `RUN` instruction. Docker rejects such a line when it parses the file, so that variant is expected to fail before building (static reading in 2026, not tested).
- **Not done:** No ATE or RPE numbers and no aligned trajectory plot were found.

---

## 6. Open items

- Diff the ORB-SLAM3 working copy against upstream V1.0. Then publish only my changes, as GPLv3 patches.
- Pin the Pangolin version and rebuild the image to check that it still builds.
- Put the X11 options into `docker-compose.yml` or a run script.
