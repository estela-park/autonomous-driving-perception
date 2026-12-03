# P2 · Random RGB Pixel Masking

[Portfolio home](../../../README.md) / [P2 overview](../README.md)

**Historical Python implementation · whole script · synthetic execution verified**

## Overview & my contribution

I proposed and implemented a data-preparation utility to suppress selected non-target or distant sign regions by replacing their pixels with random RGB values. The dataset uses class 7 (`masking`) for those regions. The script removes these labels so the altered areas become background for training. This is my idea and implementation, not an independently measured accuracy improvement.

## Technical approach

The script reads image IDs from `ImageSets`, PNG images from `JPEGImages` and YOLO labels from `Annotations`. It separates class-7 rows, converts normalized boxes to pixel rectangles, generates independent RGB values for every pixel, pastes the patch and writes the remaining labels. Images without masking labels are saved with their remaining labels unchanged.

## Visual evidence

[![Random RGB masking flow and actual synthetic before-and-after images showing two masked class-7 boxes and label removal.](../../../assets/figures/07_p2_random_rgb_masking.png)](../../../assets/figures/07_p2_random_rgb_masking.png)

*Original 2023 Python script executed in 2026 on synthetic inputs: 10,000 target-region pixels changed, none outside; two target label rows removed. No model-accuracy gain was measured.*

The [recovered CVAT evidence](../auto-labeling/README.md) shows the historical masking class, not the input used for this synthetic execution.

## Verification

The original 2023 script was executed in 2026 on a generated 640 × 480 image with five labels. A separate wrapper fixed the random seed; the historical script was not modified.

| Check | Observed |
|---|---:|
| Target boxes masked | 2 |
| Target-region pixels changed | 10,000 |
| Pixels changed outside target regions | 0 |
| Target label rows removed | 2 |
| Other label rows retained | 3 |

See the [actual execution record](../../../docs/verification/masking/masking_check.json).

## Technical retrospective

A random value can coincide with the original pixel, so 100% change is an observation for this input, not a guaranteed property. The original script assumes well-formed labels and valid box dimensions; clipping, overlap and malformed inputs need explicit validation. Random masking may introduce artificial texture. Its effect on model accuracy was not measured.

## Source availability & usage

[masking.py](masking.py) is the complete historical script with a 2026 header. Dependencies include Pillow and NumPy. Provide your own dataset in the expected layout; no team dataset is distributed.

```bash
python masking.py --data_dir path/to/dataset --imgset all.txt --output_dir out
```

## Related engineering work

[Annotation workflow](../auto-labeling/README.md) · [Verification index](../../../docs/verification/README.md)

[Portfolio home](../../../README.md) / [P2 overview](../README.md)
