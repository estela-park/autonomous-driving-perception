# Lineage: from a lane-object prototype to the P2 lane detector

[Portfolio home](../README.md)

The lane detector is the main thread that runs from P1 into P2. This page lists the four stages, the
evidence for each link, and what the evidence does **not** show.

## Stages

| # | Stage | Where | Date | What it is |
|---|---|---|---|---|
| 0 | Prototype `selectLane.cpp` | personal course workspace (not included) | 2023-05-11 | Stand-alone OpenCV program with the object-selection rules |
| 1 | P1 `HoughTransformCustom1::selectLanes` | P1 team repository; excerpt in [`../projects/p1-lane-detection/src/`](../projects/p1-lane-detection/src/) | committed 2023-05-11 | The same rules as a member function of the P1 detector |
| 2 | `HoughTransformLaneDetectorDiscr.cpp` | my local clone of the P2 team repository (not included) | committed locally 2023-06-26 | The P1 detector brought into P2. This commit was never pushed |
| 3 | `HoughTransformLaneDetectorThetaparam` | final P2 snapshot; excerpt of my part in [`../projects/p2-object-detection-sensor-fusion/lane-detector/`](../projects/p2-object-detection-sensor-fusion/lane-detector/) | early July 2023 | The final P2 detector: the left/right object split, reworked, plus new P2 rules |

## Stage 0 → 1: prototype to P1

The prototype runs the same steps in the same order:

- ROI;
- Gaussian blur;
- inverted Otsu threshold;
- closing;
- `connectedComponentsWithStats`;
- skip objects under 800 px;
- skip objects in front of the LiDAR;
- left/right rules by box centre and area.

All six rule constants are identical: 800, 2000, 100, 220, 420, 540. The differences are the `cv::`
prefixes and member variable names. Both carry the date 2023-05-11. The prototype has no version
history, so which was finished first that day is not established.

In P1, the selected left and right regions go to `getLanePosition()`, which runs a Hough step on each.
I wrote that split; a teammate later refactored the function (the current `HoughLinesP` calls). The
lineage below follows the object-selection rules, which are mine.

## Stage 1 → 2: P1 to the P2 team repository

235 of the 253 lines of the P2 file `HoughTransformLaneDetectorDiscr.cpp` are identical to P1's
`HoughTransformCustom1.cpp`, and the class name was carried over too. One change is that
`getLineParameters` now averages differently (rho = √(mean rho²), theta = mean). The underlying P1
error, which reads segment end points as (rho, theta), is still there.

The Discr commit exists only in my local clone. Code unique to Discr appears in the team repository the
next day, in a commit made from a teammate's account; in that repository the commit account does not
show who wrote a line.

## Stage 2 → 3: into the final P2 detector

The final P2 detector (`Thetaparam`) is a course-template detector that I modified heavily:

- Its `divideLines` carries the connected-object, rule-based left/right split from stages 1–2, reworked.
- New P2 rules: `processRoI` adds an adaptive threshold and a static mask; `divideLines` adds size and
  position rules and a stop-line object class; the rule thresholds move to YAML.
- Code was added while tuning filters, parameters and positions on the track.
- The current line-parameter code is the template's. A commented-out rho/theta block is a remnant of
  stage 2.

The carried-over lines and the new P2 lines are both mine, so the boundary between them does not change
the attribution. What matters is the boundary with the course template: lines that match the template
are not claimed, and a line is not counted as mine just because it differs from the template. The claim
follows the functions listed above.

## What this lineage is not

- **It is not the driving routine.** P1 did not become P2's normal-driving routine `driveN()`. That
  routine is my reshaping of the course template's drive step and is described with the P2 driving
  control, not here.
- **It is not an accuracy story.** No lane-detection accuracy was measured at any stage.
- **It does not prove the prototype came first.** Stages 0 and 1 share a date; the order within that day
  is unknown.

## Evidence

- prototype vs. P1: line comparison of the rules and constants;
- P1: commit history, reviewed read-only in 2026;
- P1 vs. Discr: line comparison (235/253) and the local Discr commit;
- Discr vs. Thetaparam: code comparison, and a line comparison with the course template;
- my own account.

[Portfolio home](../README.md)
