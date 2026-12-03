# Sub-pixel edge detection (excerpt)

[Portfolio home](../../../../README.md) / [Image processing overview](../README.md)

Course assignment, May 2023 (committed 2023-05-12).

The assignment code finds the strongest rising and falling edge across a lane mark. It takes one image
row of the horizontal Sobel derivative and uses `minMaxLoc`. That gives integer pixel positions. My block
refines both positions to sub-pixel precision.

**Excerpt:** [`src/subpixel_interpolation.excerpt.cpp`](src/subpixel_interpolation.excerpt.cpp), original
lines 90–111, unchanged. Not standalone.

## Method

Take the derivative values at the extremum and its two neighbours: A at x−1, v at x and B at x+1. Fit a
parabola through the three points. Its vertex is offset from x by

```text
δ = (A − B) / (2 · (A + B − 2v))
```

The code computes this as `(maxA - maxB)/(maxA + maxB - 2*maxv)/2` for the maximum, and in the same way
for the minimum. It then adds the integer position back. The source comment calls the curve a
"hyperbola"; the formula is the vertex of a parabola.

## Not included

The assignment's own code is not included:

- the function this block sits in;
- the edge-profile code before it: float conversion, Gaussian blur, Sobel, `minMaxLoc`;
- `main()`, which loads a test image and draws the result.

Comment lines just before the block (original lines 80–89) are not included either: their authorship
could not be separated from the assignment code.

## Test harness (2026)

[`../harness-2026/`](../harness-2026/) compiles this excerpt unchanged inside a wrapper function. The
wrapper provides `roi`, `maxloc`/`minloc`, `maxv`/`minv`, `y2` and `pts`.
[`../harness-2026/tests/test_subpixel.cpp`](../harness-2026/tests/test_subpixel.cpp) has eight synthetic
cases (S01–S08).

- **C++ build and tests (2026-12-02):** all eight passed. S03: 0.013 px error; S08: at most 0.017 px
  over 101 positions.
- **Python model of the same arithmetic (2026-11-30):**
  - an exactly sampled parabola returns its vertex, to within 10⁻³ px;
  - for a Gaussian-blurred step through blur, Sobel and `minMaxLoc`, the error is 0.013 px at a 0.4 px
    offset;
  - over 101 sub-pixel positions the error is at most 0.017 px.

## Extended verification (2026-12-03)

The C++ rerun passed all eight checks. The additional synthetic sweeps compare integer and refined positions and characterize the effect of blur and noise.

[![Subpixel error across edge positions, blur levels and added noise.](../../../../assets/verification/subpixel_error_sweep.png)](../../../../assets/verification/subpixel_error_sweep.png)

*Synthetic one-dimensional profiles. The original 101-position check remained within 0.0171 px; additional blur/noise results characterize this implementation, not lane detection accuracy.*

Data: [position](../../../../docs/verification/extended-2026-12-03/x_subpixel_position_sweep.csv) · [blur](../../../../docs/verification/extended-2026-12-03/x_subpixel_sigma_sweep.csv) · [noise](../../../../docs/verification/extended-2026-12-03/x_subpixel_noise.csv).

## Limits (kept as in 2023)

- **No bounds check.** An extremum in the first or last column reads outside the row. The harness checks
  this before calling the block.
- **No guard on the denominator.** It is only partly a problem in practice:
  - `minMaxLoc` returns the first extremum, so the offset stays within ±0.5 px, and in exact arithmetic
    the denominator cannot be zero;
  - a flat neighbourhood passed in directly gives NaN (0/0);
  - a near-flat float peak can round the denominator to zero and give an infinite position. The harness
    test S05 records this case on x86-64.

[Portfolio home](../../../../README.md) / [Image processing overview](../README.md)
