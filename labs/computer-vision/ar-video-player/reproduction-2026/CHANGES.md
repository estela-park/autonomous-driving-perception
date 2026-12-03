# Changes from the 2023 program

Base: [`../src/ar_video_player.cpp`](../src/ar_video_player.cpp), the 2023 submission (account-name path redactions only).
All files in this folder were written in 2026 with an AI coding assistant. None of them is 2023 code.

| Area | 2023 | 2026 reproduction | Why |
|---|---|---|---|
| Reference image path | absolute path in `main()` | `--reference <image>` | runs on any machine |
| Overlay | absolute video path in `main()` | `--overlay <video or image>` | same reason; a still image allows simple tests |
| Input source | `VideoCapture cap1(0)` (first camera) | `--camera <index>` or `--input <video or image sequence>`; no default camera | headless tests; no camera access unless asked for |
| Reference without descriptors | not checked | exits with code 3 and a message | nothing could be matched |
| Frame without descriptors | not checked (OpenCV returned no matches) | status `NO_FRAME_DESCRIPTORS` | explicit status |
| k-NN rows with < 2 neighbours | `m[1]` read unconditionally (out of range) | row skipped | crash fix |
| `m[1].distance == 0` | 0/0 → NaN → match rejected | row skipped explicitly | same result, made explicit |
| Point-count gate | `refPoints.size() > 4` | `matchGate = 4`, same comparison | unchanged |
| Inlier gate | `num_inliers > 50` | `inlierGate = 50`, same comparison | unchanged |
| `findHomography` failure | empty `H` rejected | empty `H`, exception, non-finite or singular `H` rejected | failure handling |
| Projected corners | used directly | rejected if not finite | failure handling |
| Overlay → quadrilateral transform | `getPerspectiveTransform`, result not checked | same call; non-finite or singular result rejected, frame left unchanged | failure handling |
| Mask | white `CV_8UC3` canvas warped with `H2` | same | unchanged |
| Compositing | `copyTo(dst, frame, mask)` | `dst.copyTo(frame, mask)`; a grayscale overlay is converted to BGR | equivalent call |
| Global state | globals for the reference and the detector | passed as arguments (`Reference`, `Params`) | testability |
| Output | window only; inlier count printed | window optional; PNG frames and a CSV report optional | headless tests |
| End of overlay video | loop stops | loop stops (no looping added) | unchanged behaviour |

Not changed: feature detector, matcher, ratio threshold, RANSAC threshold, gates, two-stage homography,
compositing method and video aspect handling.
