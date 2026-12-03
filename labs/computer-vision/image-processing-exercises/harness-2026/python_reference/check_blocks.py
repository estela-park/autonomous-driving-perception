"""Python reference model of the two 2023 image-processing blocks.

This is NOT the 2023 C++ code and not the C++ harness. It re-states the arithmetic of the unchanged
excerpts (float/double mix of the sub-pixel block; gmin/gmax search and the fused OpenCV matrix
expression of the stretching function) so that the expected outcome of each C++ test in ../tests is
known before the harness can be built. It runs the same synthetic cases and writes two figures.

Assumptions of the model (to be confirmed by the C++ harness):
- float sums are rounded to float before mixing with double (x86-64 / SSE, FLT_EVAL_METHOD 0);
- `(src - gmin) / (gmax - gmin) * 255` is evaluated by OpenCV as one convertTo(alpha, beta) in float;
- a NaN pixel value is saturated to 0 (cvRound of NaN on x86-64).

Written in 2026 with an AI coding assistant. Requires numpy and opencv-python.
Usage: python check_blocks.py <output_dir>
"""
import csv
import math
import os
import sys

import cv2
import numpy as np

F32 = np.float32
RESULTS = []


def check(tid, name, ok, detail=''):
    RESULTS.append((tid, name, 'PASS' if ok else 'FAIL', detail))
    print('%s %s %s  (%s)' % ('PASS' if ok else 'FAIL', tid, name, detail))


# ---------------- sub-pixel block (2023 lines 90-111), modelled ----------------
def div(a, b):
    with np.errstate(divide='ignore', invalid='ignore'):
        return np.float64(a) / np.float64(b)


def block_2023(roi, maxloc, maxv, minloc, minv):
    maxA, maxB = F32(roi[maxloc - 1]), F32(roi[maxloc + 1])
    minA, minB = F32(roi[minloc - 1]), F32(roi[minloc + 1])
    sub_max = F32(div(div(F32(maxA - maxB), np.float64(F32(maxA + maxB)) - 2 * maxv), 2))
    sub_min = F32(div(div(F32(minA - minB), np.float64(F32(minA + minB)) - 2 * minv), 2))
    return F32(sub_max + F32(maxloc)), F32(sub_min + F32(minloc))


def away_from_edges(roi, maxloc, minloc):
    return 1 <= maxloc <= len(roi) - 2 and 1 <= minloc <= len(roi) - 2


def refine(roi):
    minv, maxv, minloc, maxloc = cv2.minMaxLoc(roi.reshape(1, -1).astype(np.float32))
    if not away_from_edges(roi, maxloc[0], minloc[0]):
        return None
    return block_2023(roi, maxloc[0], maxv, minloc[0], minv)


def blurred_edges(up=60.4, down=140.6, sigma=1.2):
    # step blurred by a Gaussian (sigma px), sampled at pixel centres (same model as test_subpixel.cpp)
    phi = lambda z: 0.5 * math.erfc(-z / math.sqrt(2.0))
    row = np.array([50 + 150 * (phi((x - up) / sigma) - phi((x - down) / sigma)) for x in range(200)], np.float32)
    img = np.repeat(row[None, :], 15, axis=0)
    blur = cv2.GaussianBlur(img, (0, 0), 1.0)
    dx = cv2.Sobel(blur, cv2.CV_32F, 1, 0, ksize=3)
    return dx[7].copy()


def subpixel_checks(out):
    x = np.arange(50, dtype=np.float64)
    roi = (np.maximum(0, 50 - (x - 10.3) ** 2) - np.maximum(0, 50 - (x - 30.7) ** 2)).astype(np.float32)
    mx, mn = refine(roi)
    check('S01', 'exact parabola vertex', abs(mx - 10.3) < 1e-3 and abs(mn - 30.7) < 1e-3, 'max=%.5f min=%.5f' % (mx, mn))

    roi = np.zeros(20, np.float32)
    roi[4:7] = (1, 3, 1)
    roi[14:17] = (-1, -3, -1)
    mx, mn = refine(roi)
    check('S02', 'symmetric peak stays at the integer position', mx == 5 and mn == 15, 'max=%g min=%g' % (mx, mn))

    roi = blurred_edges()
    mx, mn = refine(roi)
    e1, e2 = abs(mx - 60.4), abs(mn - 140.6)
    check('S03', 'blurred step edges within 0.1 px', e1 < 0.1 and e2 < 0.1,
          'rising=%.4f err=%.4f, falling=%.4f err=%.4f' % (mx, e1, mn, e2))
    s03 = (roi, mx, mn)

    roi = np.full(10, 5, np.float32)
    roi[8] = -5
    mx, _ = block_2023(roi, 4, 5.0, 8, -5.0)
    check('S04', 'characterization: flat neighbourhood gives NaN', bool(np.isnan(mx)), 'max x=%s' % mx)

    roi = np.zeros(12, np.float32)
    roi[3], roi[4], roi[5], roi[9] = np.nextafter(F32(1), F32(0)), 1, 1, -1
    mx, _ = refine(roi)
    check('S05', 'characterization: float rounding can zero the denominator', not np.isfinite(mx), 'max x=%s' % mx)

    roi = np.zeros(10, np.float32)
    roi[0], roi[5] = 9, -9
    check('S06', 'extremum at column 0 is caught before the 2023 lines run', refine(roi) is None)

    s = 12345
    worst, max_off = 0, 0.0
    for _ in range(1000):
        vals = []
        for _ in range(21):
            s ^= (s << 13) & 0xFFFFFFFF
            s ^= s >> 17
            s ^= (s << 5) & 0xFFFFFFFF
            vals.append(F32(F32(s % 2001) / F32(10) - F32(100)))
        roi = np.array(vals, np.float32)
        minv, maxv, minloc, maxloc = cv2.minMaxLoc(roi.reshape(1, -1))
        if not away_from_edges(roi, maxloc[0], minloc[0]):
            continue
        a, b = block_2023(roi, maxloc[0], maxv, minloc[0], minv)
        o = max(abs(a - maxloc[0]), abs(b - minloc[0]))
        max_off = max(max_off, float(o))
        worst += o > 0.5 + 1e-6
    check('S07', 'offsets from minMaxLoc extrema stay within 0.5 px', worst == 0, 'max offset=%.4f' % max_off)

    worst_err, refined = 0.0, True
    for k in range(101):
        up = 60.0 + k / 100.0
        r = refine(blurred_edges(up, 140.6))
        if r is None:
            refined = False
            continue
        worst_err = max(worst_err, abs(float(r[0]) - up))
    check('S08', 'bias sweep over 101 edge positions: max error < 0.05 px', refined and worst_err < 0.05,
          'max error=%.4f px' % worst_err)

    # figure: derivative profile with true and refined edge positions
    roi, mx, mn = s03
    W, H, x0, x1 = 1000, 320, 40, 170
    img = np.full((H, W, 3), 255, np.uint8)
    seg = roi[x0:x1 + 1]
    sx = lambda xx: int(round((xx - x0) / (x1 - x0) * (W - 40) + 20))
    sy = lambda v: int(round(H / 2 - v / (np.abs(seg).max() * 1.15) * (H / 2 - 40)))
    cv2.line(img, (20, sy(0)), (W - 20, sy(0)), (200, 200, 200), 1)
    pts = np.array([[sx(x0 + i), sy(v)] for i, v in enumerate(seg)], np.int32)
    cv2.polylines(img, [pts], False, (80, 80, 80), 1, cv2.LINE_AA)
    for xi, v in zip(range(x0, x1 + 1), seg):
        cv2.circle(img, (sx(xi), sy(v)), 2, (80, 80, 80), -1)
    for true_x, est in ((60.4, mx), (140.6, mn)):
        cv2.line(img, (sx(true_x), 30), (sx(true_x), H - 30), (0, 160, 0), 1)
        cv2.line(img, (sx(est), 40), (sx(est), H - 40), (0, 0, 220), 1, cv2.LINE_AA)
    cv2.putText(img, 'Sobel-x row of a blurred step (synthetic). green: true edge, red: 2023 refinement (overlap at this scale)',
                (20, 20), cv2.FONT_HERSHEY_SIMPLEX, 0.45, (0, 0, 0), 1, cv2.LINE_AA)
    cv2.putText(img, 'rising %.3f (true 60.4)   falling %.3f (true 140.6)   - 2026 Python reference model' % (mx, mn),
                (20, H - 10), cv2.FONT_HERSHEY_SIMPLEX, 0.45, (0, 0, 0), 1, cv2.LINE_AA)
    cv2.imwrite(os.path.join(out, 'ip_subpixel_profile.png'), img)


# ---------------- percentile stretching (2023 lines 49-82), modelled ----------------
def stretch_2023(src):
    hist = np.bincount(src.ravel(), minlength=256).astype(np.float32) if src.size else np.zeros(256, np.float32)
    gmin, gmax = 0, 255
    ratio = int(src.shape[1] * src.shape[0] * 0.01) if src.size else 0
    s = 0
    for i in range(255):  # i < 255: level 255 is never visited
        s = int(F32(s) + hist[i])
        if s >= ratio:
            gmin = i
            break
    s = 0
    for i in range(255, -1, -1):
        s = int(F32(s) + hist[i])
        if s >= ratio:
            gmax = i
            break
    if src.size == 0:
        return src.copy(), gmin, gmax
    inv = div(1.0, gmax - gmin)
    alpha, beta = F32(inv * 255), F32((-gmin * inv) * 255)
    with np.errstate(invalid='ignore', over='ignore'):
        v = src.astype(np.float32) * alpha + beta
    v = np.where(np.isnan(v), 0, v)  # assumption: cvRound(NaN) saturates to 0 on x86-64
    return np.clip(np.rint(v), 0, 255).astype(np.uint8), gmin, gmax


def cycling(lo, hi):
    return (lo + np.arange(10000) % (hi - lo + 1)).astype(np.uint8).reshape(100, 100)


def mapping_error(src, dst, gmin, gmax):
    e = np.clip(np.round((src.astype(np.float64) - gmin) * 255.0 / (gmax - gmin)), 0, 255)
    return int(np.max(np.abs(e - dst)))


def stretching_checks(out):
    src = cycling(100, 150)
    dst, a, b = stretch_2023(src)
    mono = all(np.diff([dst.ravel()[np.argmax(src.ravel() == v)] for v in np.unique(src)]) >= 0)
    check('H01', 'narrow range is stretched to 0..255, monotonic',
          a == 100 and b == 150 and dst.min() == 0 and dst.max() == 255 and mapping_error(src, dst, a, b) <= 1 and mono,
          'gmin=%d gmax=%d' % (a, b))
    src2 = cycling(100, 150)
    flat = src2.ravel()
    flat[0:100:2], flat[1:101:2] = 0, 255
    dst2, a, b = stretch_2023(src2)
    check('H02', '0.5 % outliers are ignored', a >= 100 and b <= 150 and mapping_error(src2, dst2, a, b) <= 1,
          'gmin=%d gmax=%d' % (a, b))
    src3 = cycling(100, 150)
    src3.ravel()[:100] = 0
    _, a, b = stretch_2023(src3)
    check('H03', 'characterization: 1 % outliers at 0 are not excluded (s >= ratio)', a == 0, 'gmin=%d gmax=%d' % (a, b))
    dst4, a, b = stretch_2023(np.full((100, 100), 128, np.uint8))
    check('H04', 'characterization: constant image, gmax - gmin = 0 (output recorded)', a == 128 and b == 128,
          'gmin=%d gmax=%d model output values: %s (NaN mapped to 0 by assumption)' % (a, b, sorted(set(dst4.ravel().tolist()))))
    dst5, a, b = stretch_2023(np.zeros((0, 0), np.uint8))
    check('H05', 'empty image', dst5.size == 0, 'gmin=%d gmax=%d' % (a, b))
    src6 = (100 + np.arange(81) % 20).astype(np.uint8).reshape(9, 9)
    dst6, a, b = stretch_2023(src6)
    check('H06', 'characterization: under 100 pixels -> ratio 0 -> no stretching',
          a == 0 and b == 255 and np.array_equal(src6, dst6), 'gmin=%d gmax=%d' % (a, b))
    _, a, b = stretch_2023(np.full((100, 100), 255, np.uint8))
    check('H07', 'characterization: gmin keeps its default 0 for an all-255 image', a == 0 and b == 255,
          'gmin=%d gmax=%d' % (a, b))

    # figure: low-contrast synthetic image with 0.5 % outliers, before and after
    yy, xx = np.mgrid[0:240, 0:320]
    img = (110 + 30 * (xx / 319.0) + 8 * np.sin(yy / 9.0) * np.cos(xx / 13.0)).astype(np.uint8)
    rng = np.random.default_rng(1)
    idx = rng.choice(img.size, int(img.size * 0.005), replace=False)
    img.ravel()[idx[: len(idx) // 2]] = 0
    img.ravel()[idx[len(idx) // 2:]] = 255
    out_img, a, b = stretch_2023(img)

    def hist_panel(im, g0=None, g1=None):
        h = np.bincount(im.ravel(), minlength=256).astype(np.float64)
        panel = np.full((120, 256, 3), 255, np.uint8)
        top = np.sort(h)[-2] if np.count_nonzero(h) > 1 else h.max()
        for v in range(256):
            hh = int(min(1.0, h[v] / max(top, 1)) * 110)
            cv2.line(panel, (v, 119), (v, 119 - hh), (60, 60, 60), 1)
        for g in (g0, g1):
            if g is not None:
                cv2.line(panel, (g, 0), (g, 119), (0, 0, 220), 1)
        return cv2.resize(panel, (320, 120), interpolation=cv2.INTER_NEAREST)

    left = np.vstack([cv2.cvtColor(img, cv2.COLOR_GRAY2BGR), hist_panel(img, a, b)])
    right = np.vstack([cv2.cvtColor(out_img, cv2.COLOR_GRAY2BGR), hist_panel(out_img)])
    sheet = np.hstack([left, np.full((left.shape[0], 10, 3), 255, np.uint8), right])
    sheet = cv2.copyMakeBorder(sheet, 30, 26, 0, 0, cv2.BORDER_CONSTANT, value=(255, 255, 255))
    cv2.putText(sheet, 'input (synthetic, 0.5 %% outliers)   gmin=%d gmax=%d     output' % (a, b), (8, 20),
                cv2.FONT_HERSHEY_SIMPLEX, 0.45, (0, 0, 0), 1, cv2.LINE_AA)
    cv2.putText(sheet, '2026 Python reference model of the 2023 function', (8, sheet.shape[0] - 8),
                cv2.FONT_HERSHEY_SIMPLEX, 0.45, (0, 0, 0), 1, cv2.LINE_AA)
    cv2.imwrite(os.path.join(out, 'ip_stretching_example.png'), sheet)


def main(out):
    os.makedirs(out, exist_ok=True)
    subpixel_checks(out)
    stretching_checks(out)
    with open(os.path.join(out, 'ip_reference_check_results.csv'), 'w', newline='') as f:
        w = csv.writer(f)
        w.writerow(['test', 'name', 'result', 'detail'])
        w.writerows(RESULTS)
    fails = sum(r[2] == 'FAIL' for r in RESULTS)
    print('opencv-python', cv2.__version__, 'numpy', np.__version__)
    print('ALL PASSED' if fails == 0 else 'FAILURES: %d' % fails)
    return 0 if fails == 0 else 1


if __name__ == '__main__':
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    sys.exit(main(sys.argv[1]))
