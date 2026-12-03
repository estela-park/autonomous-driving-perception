# Architecture: P2 module roles

[Portfolio home](../../README.md)

![P2 module roles diagram, drawn in April 2024](p2-module-roles-2024.png)

**Caption.** This diagram of the P2 system (`ObjectDetectionSystem`) was drawn **in April 2024**, about
nine months after the project, as a record of my role. It was not a 2023 design document, and it is used
in this repository as supporting evidence only. The original transparent image is preserved in the historical archive. This display copy has only been composited onto a white background for light/dark theme readability; its content and dimensions are unchanged. Embedded editor data was removed in an earlier archival copy. **Part of the attribution was corrected in 2026** (see below), not redrawn.

For the current retrospective system architecture, see [P2 overview](../../projects/p2-object-detection-sensor-fusion/README.md#code-flow-in-the-final-2023-snapshot).

## How to read the 2024 diagram

- **Purple shapes** are the areas I marked as my own work in 2024:
  - `HoughTransformLaneDetector`;
  - `RTSubscriber` (**corrected in 2026**, see below);
  - `ClusterLidarPoints`;
  - `AlignCamBEV`;
  - the `driveN / driveO` decision step;
  - two items in the annotation workspace.
- **`driveN / driveO`** share one purple shape. The claim is the driving-control structure: `driveO()`
  and the per-object handlers, and `driveN()` as my reshaping of the template drive step. The PID
  controller and the template drive code inside `driveN()` are not claimed.
- **"Auto ML"** in the annotation workspace means the **automated annotation pipeline** (draft labels
  from the current detector). It is not AutoML. I built the automatic labelling program; the manual
  labelling was not my work.
- **"random masking"** is the random RGB pixel-masking script. The whole script is mine.
- **"수식교정"** (Korean, "formula correction") under `drawLiDARpoints` marks that I corrected the LiDAR
  coordinate projection formula. The rest of that function is not claimed.
- White shapes (CVAT, YOLO v3, the node's callbacks, image warping) are tools, template parts or a
  teammate's work that I do not claim.

## Corrections made in 2026

A read-only review of the team repository and my own second look in 2026 changed some of what the 2024
diagram says:

| Diagram item | 2024 mark | 2026 status |
|---|---|---|
| `RTSubscriber` | purple (mine) | **Not claimed.** It was probably written by another teammate; its first author is not confirmed. The empty-detection sentinel and the box clamps in `getbBox()` were implemented jointly with a teammate |
| `ClusterLidarPoints` | purple | Mine as a whole module, not only the DBSCAN functions |
| `AlignCamBEV` | purple | The association logic, core and debug views are mine. Camera calibration, the homography and its values are a teammate's |
| `driveN / driveO` | purple | As above; also includes the missing-lane compensation (`correctMissingLanes()` and the lane-position block of `run()`), which the diagram does not show separately |
| "random masking" | purple | Mine as a whole script |
| "Auto ML" | purple | The whole automatic labelling program (class, inference hookup, label conversion, loader branch, run mode), on top of course-provided YOLOv3 code that is not claimed |

## The diagram and the code flow are different things

This diagram shows **who did what**, as recorded in 2024 and corrected above. It does not show data
flow, and it is not a design document from 2023. The data flow of the final 2023 code is drawn
separately in the
[P2 README](../../projects/p2-object-detection-sensor-fusion/README.md#code-flow-in-the-final-2023-snapshot).
That README has two paths:

- **Driving control.** Lane position and the widest YOLOv3 box drive `driveO()` / `driveN()`. By design,
  `driveN()` handles normal driving; in the final code, a sentinel box sends normal driving through
  `driveO()`'s default branch to `driveN()`.
- **Camera–LiDAR association.** DBSCAN centres are matched to boxes by `AlignCamBEV`. This was computed
  in the final snapshot but **not used for driving decisions**.

Its BEV debug view was also commented out. The diagram does not show either fact.

[Portfolio home](../../README.md)
