# Development notes (AR video player)

Written in 2026 from the 2023 files and build logs. No code was changed.

## Timeline

| Date (KST) | Step | Evidence |
|---|---|---|
| 2023-05-19 | Mask-generation prototype built as a separate target | course build log, prototype file |
| 2023-05-25 15:04 | Player built | course build log |
| 2023-05-25 15:14 | Player committed to the course assignment repository | commit history |

The build log does not establish runtime. A historical live demonstration recording was subsequently recovered in 2026; see [AR overview](../README.md#historical-live-demonstration). This recording is not a 2026 rerun of the original source.

## Mask prototype (2023-05-19, not included)

The prototype tested one question before it went into the player: how to composite a warped image
without black borders covering the camera frame.

- **Prototype:** `generateMask(refSize, frameSize, corners)` created a white image the size of the
  content. It computed its own 4-point transform from the content corners to `corners`, and warped the
  white image into the frame size. The warped white region is the mask.
- **Player:** `generateMask(toAugmentSize, frameSize, H, mask)` takes the transform `H` as an argument
  instead of computing it again. The mask is warped with **the same** `H2` that warps the video frame,
  so mask and content line up exactly by construction.

The prototype's code is not included; only this description is.

## Design notes

- **Two homographies, two estimators.**
  - Reference → frame comes from noisy matches, so it uses `findHomography` with RANSAC (3 px).
  - Video → quadrilateral has exactly four known corner pairs, so it uses `getPerspectiveTransform`.
- **Rejecting false detections.** A frame is accepted only if:
  - more than four point pairs survive the ratio test;
  - RANSAC returns a non-empty `H`;
  - more than 50 inliers support it.

  A comment in the code records 15 as the threshold tried with ORB. ORB and Hamming-distance matching
  remain as commented-out alternatives.
- **Match selection.** A commented-out first approach kept the best 80 matches after sorting by
  distance. The final version uses the ratio test (0.7) on k = 2 neighbours.
- **Failure handling.** When a frame is not accepted, the four corners are set to zero, `match_desc`
  returns `false`, and the frame is shown without an overlay. The program ends when the camera or the
  video runs out of frames, or when Esc is pressed.

## Open points (not changed in the code)

- The ratio test does not check that two neighbours were returned (`m[1]` can be out of range).
- The reference image and video paths are absolute paths in `main()`.
- No timing was measured.
