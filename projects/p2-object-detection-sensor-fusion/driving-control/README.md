# P2 · Object-aware Driving Control

[Portfolio home](../../../README.md) / [P2 overview](../README.md)

**Historical C++ implementation · source excerpt**

## Overview & my contribution

I designed the split between normal lane following (`driveN`) and class-specific response (`driveO`), implemented missing-lane compensation, dispatch and handlers, and integrated these components into the run loop. The PID, speed control and template drive step inside `driveN` are course code; calibration and image warping are teammates' work.

## Technical approach

`correctMissingLanes()` estimates the centre from left/right lane positions. If one side is `-1`, the missing side is reconstructed using a 450 px lane width; if both are missing, the image centre is used (zero lane-centre error, intended straight driving).

The final snapshot selects the widest detection box, not the nearest LiDAR object.

| Class | Final dispatch |
|---|---|
| 0 / 1 | `handleRoundabout(-1 / 1, nearObj)` |
| 2 / 3 | `handleHault()`; stop-line-triggered stop and timed resumption |
| 4 | `handleToyCar()` call disabled; `driveN()` instead |
| 5 | `handleTrafficLight()`; HLS red-pixel test and box-width gate |
| Other / sentinel | `driveN()` fallback |

`handleDynamicObs()` is a separate disabled handler. The stop-sign/crosswalk branches publish a stop and wait five seconds after detecting a stop line; the traffic-light branch checks for more than five red pixels and a box wider than 80 px. These are historical thresholds, not validated safety policies. In the recovered annotation schema class 4 is named `uturn`; the final dispatch labels class 4 as Toy Car. The names should not be treated as proof of identical label semantics across versions.

## Visual evidence

[![Intended and final driving-control branches, empty-list and sentinel fallback paths, disabled Toy Car handler, and three historical traffic-light frames.](../../../assets/figures/03_p2_driving_control.png)](../../../assets/figures/03_p2_driving_control.png)

*Intended design versus the final 2023 dispatch; original traffic-light stop, green transition and departure frames illustrate that sequence only.*

## Technical retrospective

**Interface contract.** The direct `driveN()` branch checks `mBBox.empty()`. In the final system, `RTSubscriber` normally returns `[-1, -1, -1, -1, -1]` for no detection, so the list is not empty. The sentinel enters `driveO()` and reaches its default lane-following branch. This fallback explains the continuing normal driving, including through curves; it was not a deliberately implemented fix for the mismatch. A consistent no-detection contract and explicit tests would be preferable.

**Toy-car obstacle task.** From my recollection of the physical driving trials, the task was introduced late. Limited YOLO training and unreliable box-based distance estimates made two consecutive obstacles difficult to handle consistently. I repeatedly enabled and disabled the dedicated handler during trials; its call is commented out in the final preserved snapshot. The lesson was to improve perception reliability and spatial estimation before relying on object-specific control.

## Verification and source availability

Historical traffic-light frames show the stop-and-go sequence, not every handler or a complete autonomous lap. The final node was not rerun in 2026. The [C++ excerpt](object_detection_system.excerpt.cpp) contains the run-loop blocks, compensation, handlers and `driveO()`; the surrounding ROS1 stack, template and calibration are excluded. No measured driving performance is claimed.

## Related engineering work

[Lane detector](../lane-detector/README.md) · [Association (not used for control)](../camera-lidar-association/README.md)

[Portfolio home](../../../README.md) / [P2 overview](../README.md)
