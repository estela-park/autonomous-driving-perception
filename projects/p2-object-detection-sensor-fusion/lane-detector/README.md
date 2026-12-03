# P2 · Lane Detector

[Portfolio home](../../../README.md) / [P2 overview](../README.md)

**Historical C++ implementation · excerpt · not standalone**

## Overview & my contribution

I brought the connected-object lane selection from P1 into P2 and reworked it for the competition track. The final `HoughTransformLaneDetectorThetaparam` combines the inherited left/right object split with new ROI, size and position rules, including stop-line detection. I tuned filters, positions and rule parameters during track work.

## Technical approach

- `processRoI()`: adaptive thresholding and static mask processing.
- `divideLines()`: connected-object rules separate left, right and stop-line candidates; thresholds move into YAML.
- `getLinePositionX()` / `getLanePosition()`: produce left and right lane positions for control.

The detector remains based on the course template. I do not claim the class skeleton, active line-parameter calculation, drawing helpers or Hough constants. The P1 → Discr → Thetaparam lineage is about the detector, not the later `driveN()` routine.

## Evidence and verification

The retained excerpt follows the final 2023 source and code comparisons. The [P1 visual reconstruction](../../p1-lane-detection/README.md) illustrates the earlier method; it is not an execution of this P2 detector. No standalone rebuild or lane-accuracy measurement is available for this snapshot.

## Technical retrospective

Object-first separation made it possible to apply different lane and stop-line rules before calculating lane positions. The tradeoff is dependence on the camera setup, hard-coded assumptions and tuning; `processRoI()` reads a mask from a fixed path on the vehicle computer. A portable configuration and controlled tests across different track conditions would be useful next steps, not completed work.

## Source availability

[Thetaparam lane rules excerpt](thetaparam_lane_rules.excerpt.cpp) retains original ranges 36–43 and 102–472, with 17 template-matching lines replaced by omission markers. The source does not compile independently. The full template and calibration files are excluded.

## Related engineering work

[P1 lane detection](../../p1-lane-detection/README.md) · [Algorithm lineage](../../../docs/lineage-p1-to-p2.md) · [Driving control](../driving-control/README.md)

[Portfolio home](../../../README.md) / [P2 overview](../README.md)
