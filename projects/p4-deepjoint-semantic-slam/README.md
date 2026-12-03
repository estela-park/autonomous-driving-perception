# P4 · DeepJoint Semantic Mapping

[Portfolio home](../../README.md)

**July–August 2023 · research & design · implementation not completed**

## Overview & my contribution

The three-person final project investigated segmentation-assisted monocular SLAM. I narrowed the team's broad scale/mapping question to a concrete design question: can the semantic class observed at a 2D keypoint be stored on its corresponding 3D map point? I outlined where to read the class, where to store it and how to display it. The overall problem redefinition was a team discussion. I do not claim teammates' CARLA/YOLOP work or upstream SLAM algorithms.

## Proposed technical approach

| Step | Proposed change |
|---|---|
| Read class | Look up the segmentation class at the 2D keypoint pixel |
| Associate | Use the existing keypoint index in `KeyFrame` to find its matched `MapPoint` |
| Store | Add a `clsID` attribute to `MapPoint` |
| Display | Colour map points by class in `MapDrawer::DrawMapPoints()` |

In ORB-SLAM3 V1.0, `mvKeysUn` and `mvpMapPoints` are index-aligned; a map point retains its keyframe observations. The design would reuse this existing correspondence rather than invent a new 2D–3D matching algorithm. My code-reading experience in keyframe and loop-closing logic is recollection; no contemporaneous written analysis survives.

## Visual design

[![Conceptual diagram of class IDs on 2D keypoints transferred to corresponding 3D map points for class-coloured display.](../../assets/figures/09_p4_semantic_mapping.png)](../../assets/figures/09_p4_semantic_mapping.png)

*2023 semantic mapping proposal: transfer class IDs from 2D keypoints to matched 3D map points. Conceptual design only; not implemented or validated.*

## Technical retrospective

A robust implementation would require a policy for conflicting semantic observations, segmentation errors at boundaries, map-point fusion and culling, and serialization of the new field. Class-coloured display is not equivalent to improving monocular scale, tracking or map accuracy. Filtering or down-weighting moving-object points would be a separate design and experiment.

During the project I also surveyed pruning and quantization and shared a summary with the team; no compression experiment or training was carried out.

## Evidence and source availability

This is a design record reconstructed from the project presentation and notes. No semantic mapping source or generated semantic map was recovered; the team repository contains teammate data/training work rather than my SLAM implementation. YOLOP integration was not completed, and an illustrated DSP-SLAM run has no verified operator. No implementation, quantitative accuracy or scale improvement is claimed. There is no executable P4 code in this repository.

## Related engineering work

[Dockerized ORB-SLAM3 environment](../p3-orb-slam3-environment/README.md)

[Portfolio home](../../README.md)
