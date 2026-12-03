"""Python reference check for the 2026 AR reproduction.

This is NOT the C++ program. It mirrors the logic of ../../src/ar_core.cpp with the same OpenCV calls
and parameters, on the same program-generated images as ../test_ar_core.cpp, so that the expected
outcome of each C++ test is known before the C++ code can be built. It also writes result images.

Written in 2026 with an AI coding assistant. Requires numpy and opencv-python >= 4.4.
Usage: python check_ar_pipeline.py <output_dir>
"""
import csv
import os
import sys

import cv2
import numpy as np

RATIO, RANSAC_PX, MATCH_GATE, INLIER_GATE = 0.7, 3.0, 4, 50
REF_SIZE, FRAME_SIZE = (400, 300), (960, 720)  # (width, height)
REF_SEED, OTHER_SEED = 2026, 7
QUAD = np.float32([[180, 110], [760, 160], [700, 600], [220, 560]])


# ---- synthetic images (same sequence as tests/synthetic.hpp) ----
class XorShift32:
    def __init__(self, seed):
        self.s = seed or 1

    def next(self):
        s = self.s
        s ^= (s << 13) & 0xFFFFFFFF
        s ^= s >> 17
        s ^= (s << 5) & 0xFFFFFFFF
        self.s = s
        return s

    def range(self, lo, hi):
        return lo + self.next() % (hi - lo)


def make_texture(size, seed, shapes=150):
    w, h = size
    rng = XorShift32(seed)
    img = np.full((h, w), rng.range(60, 200), np.uint8)
    for _ in range(shapes):
        kind = rng.range(0, 3)
        gray = rng.range(0, 256)
        ax = rng.range(0, w)
        ay = rng.range(0, h)
        if kind == 0:
            cv2.circle(img, (ax, ay), rng.range(4, 40), gray, -1)
        elif kind == 1:
            dx = rng.range(-60, 61)
            dy = rng.range(-60, 61)
            cv2.rectangle(img, (ax, ay), (ax + dx, ay + dy), gray, -1)
        else:
            bx = rng.range(0, w)
            by = rng.range(0, h)
            cv2.line(img, (ax, ay), (bx, by), gray, rng.range(1, 5))
    return img


def rect_corners(size):
    w, h = size
    return np.float32([[0, 0], [w - 1, 0], [w - 1, h - 1], [0, h - 1]])


def place_with_perspective(ref, frame_size, quad, background):
    H = cv2.getPerspectiveTransform(rect_corners((ref.shape[1], ref.shape[0])), np.float32(quad))
    gray = np.full((frame_size[1], frame_size[0]), background, np.uint8)
    cv2.warpPerspective(ref, H, frame_size, dst=gray, flags=cv2.INTER_LINEAR, borderMode=cv2.BORDER_TRANSPARENT)
    return cv2.cvtColor(gray, cv2.COLOR_GRAY2BGR)


# ---- mirror of src/ar_core.cpp ----
def usable_h(H):
    return H is not None and H.shape == (3, 3) and np.all(np.isfinite(H)) and abs(np.linalg.det(H)) > 1e-12


def compute_reference(ref_gray, feature):
    kps, desc = feature.detectAndCompute(ref_gray, None)
    return {'size': (ref_gray.shape[1], ref_gray.shape[0]), 'kps': kps, 'desc': desc}


def ref_valid(ref):
    return ref['size'][0] > 1 and ref['size'][1] > 1 and ref['desc'] is not None and len(ref['desc']) > 0


def filter_matches(knn, ratio):
    good = []
    for m in knn:
        if len(m) < 2 or not (m[1].distance > 0):
            continue
        if m[0].distance / m[1].distance < ratio:
            good.append(m[0])
    return good


def validate_match(p1, p2):
    if len(p1) != len(p2) or len(p1) <= MATCH_GATE:
        return 'TOO_FEW_MATCHES', None, 0
    try:
        H, mask = cv2.findHomography(np.float32(p1), np.float32(p2), cv2.RANSAC, RANSAC_PX)
    except cv2.error:
        return 'HOMOGRAPHY_FAILED', None, 0
    if H is None or mask is None:
        return 'HOMOGRAPHY_FAILED', None, 0
    if not usable_h(H):
        return 'INVALID_HOMOGRAPHY', None, 0
    inl = int(np.count_nonzero(mask))
    if inl <= INLIER_GATE:
        return 'TOO_FEW_INLIERS', None, inl
    return 'ACCEPTED', H, inl


def match_frame(ref, frame, feature, matcher):
    r = {'status': 'EMPTY_FRAME', 'kps': 0, 'good': 0, 'inliers': 0, 'corners': None}
    if frame is None or frame.size == 0:
        return r
    if not ref_valid(ref):
        r['status'] = 'NO_REFERENCE_DESCRIPTORS'
        return r
    kps, desc = feature.detectAndCompute(frame, None)
    r['kps'] = len(kps)
    if desc is None or len(desc) == 0:
        r['status'] = 'NO_FRAME_DESCRIPTORS'
        return r
    good = filter_matches(matcher.knnMatch(ref['desc'], desc, k=2), RATIO)
    r['good'] = len(good)
    p1 = [ref['kps'][m.queryIdx].pt for m in good]
    p2 = [kps[m.trainIdx].pt for m in good]
    r['status'], H, r['inliers'] = validate_match(p1, p2)
    if r['status'] != 'ACCEPTED':
        return r
    corners = cv2.perspectiveTransform(rect_corners(ref['size']).reshape(-1, 1, 2), H).reshape(-1, 2)
    if not np.all(np.isfinite(corners)):
        r['status'] = 'INVALID_HOMOGRAPHY'
        return r
    r['corners'] = corners
    return r


def calc_homography(overlay_size, corners):
    if overlay_size[0] < 2 or overlay_size[1] < 2 or corners is None or len(corners) != 4:
        return None
    try:
        t = cv2.getPerspectiveTransform(rect_corners(overlay_size), np.float32(corners))
    except cv2.error:
        return None
    return t if usable_h(t) else None


def generate_mask(overlay_size, frame_size, H2):
    white = np.full((overlay_size[1], overlay_size[0], 3), 255, np.uint8)
    return cv2.warpPerspective(white, H2, frame_size)


def composite_overlay(frame, overlay, corners):
    if frame is None or overlay is None or frame.ndim != 3:
        return False, None
    src = cv2.cvtColor(overlay, cv2.COLOR_GRAY2BGR) if overlay.ndim == 2 else overlay
    size = (src.shape[1], src.shape[0])
    H2 = calc_homography(size, corners)
    if H2 is None:
        return False, None
    fs = (frame.shape[1], frame.shape[0])
    dst = cv2.warpPerspective(src, H2, fs)
    mask = generate_mask(size, fs, H2)
    np.copyto(frame, dst, where=mask > 0)  # Mat::copyTo with a 3-channel mask (per element)
    return True, mask


# ---- checks ----
RESULTS = []


def check(tid, name, ok, detail=''):
    RESULTS.append((tid, name, 'PASS' if ok else 'FAIL', detail))
    print('%s %s %s  (%s)' % ('PASS' if ok else 'FAIL', tid, name, detail))


def quad_mask(size, quad):
    m = np.zeros((size[1], size[0]), np.uint8)
    cv2.fillConvexPoly(m, np.round(np.float32(quad)).astype(np.int32), 255)
    return m


def label(img, text):
    out = img.copy() if img.ndim == 3 else cv2.cvtColor(img, cv2.COLOR_GRAY2BGR)
    cv2.rectangle(out, (0, 0), (out.shape[1], 34), (0, 0, 0), -1)
    cv2.putText(out, text, (8, 24), cv2.FONT_HERSHEY_SIMPLEX, 0.7, (255, 255, 255), 2, cv2.LINE_AA)
    return out


def fit(img, w=480):
    h = int(round(img.shape[0] * w / img.shape[1]))
    return cv2.resize(img, (w, h), interpolation=cv2.INTER_AREA)


def overlay_frame(i, size=(320, 180)):
    """Program-generated 'video' frame: colour bands and a frame counter."""
    w, h = size
    img = np.zeros((h, w, 3), np.uint8)
    for k in range(8):
        cv2.rectangle(img, (k * w // 8, 0), ((k + 1) * w // 8, h), ((37 * (k + i)) % 256, (91 * k) % 256, 200), -1)
    cv2.putText(img, 'OVERLAY %02d' % i, (20, h // 2 + 12), cv2.FONT_HERSHEY_SIMPLEX, 1.0, (255, 255, 255), 2, cv2.LINE_AA)
    return img


def main(out):
    os.makedirs(out, exist_ok=True)
    sift = cv2.SIFT_create()
    bf = cv2.BFMatcher()  # NORM_L2
    ref_img = make_texture(REF_SIZE, REF_SEED)
    ref = compute_reference(ref_img, sift)
    check('T00', 'synthetic reference has descriptors', ref_valid(ref), 'keypoints=%d' % len(ref['kps']))

    knn = [(), (cv2.DMatch(1, 0, 10.0),), (cv2.DMatch(2, 0, 10.0), cv2.DMatch(2, 1, 100.0)),
           (cv2.DMatch(3, 0, 90.0), cv2.DMatch(3, 1, 100.0))]
    g = filter_matches(knn, RATIO)
    check('T01', 'ratio test skips rows with < 2 neighbours', len(g) == 1 and g[0].queryIdx == 2, 'kept=%d' % len(g))
    check('T02', 'ratio test rejects 0/0', filter_matches([(cv2.DMatch(0, 0, 0.0), cv2.DMatch(0, 1, 0.0))], RATIO) == [])
    flat_ref = compute_reference(np.full((REF_SIZE[1], REF_SIZE[0]), 128, np.uint8), sift)
    check('T03', 'flat reference has no descriptors', not ref_valid(flat_ref), 'keypoints=%d' % len(flat_ref['kps']))
    r = match_frame(ref, np.zeros((0, 0, 3), np.uint8), sift, bf)
    check('T04', 'empty frame', r['status'] == 'EMPTY_FRAME', r['status'])
    r = match_frame(ref, np.full((FRAME_SIZE[1], FRAME_SIZE[0], 3), 128, np.uint8), sift, bf)
    check('T05', 'featureless frame', r['status'] == 'NO_FRAME_DESCRIPTORS', r['status'])

    frame = place_with_perspective(ref_img, FRAME_SIZE, QUAD, 90)
    r = match_frame(ref, frame, sift, bf)
    err = float(np.max(np.linalg.norm(r['corners'] - QUAD, axis=1))) if r['corners'] is not None else float('nan')
    check('T06', 'known perspective accepted, corner error <= 2 px', r['status'] == 'ACCEPTED' and err <= 2.0,
          '%s kps=%d good=%d inliers=%d max_corner_err=%.3f px' % (r['status'], r['kps'], r['good'], r['inliers'], err))
    frame_t06 = frame.copy()

    other = cv2.cvtColor(make_texture(FRAME_SIZE, OTHER_SEED), cv2.COLOR_GRAY2BGR)
    r7 = match_frame(ref, other, sift, bf)
    check('T07', 'frame without the target is rejected', r7['status'] != 'ACCEPTED',
          '%s good=%d inliers=%d' % (r7['status'], r7['good'], r7['inliers']))

    four = [(0, 0), (10, 0), (10, 10), (0, 10)]
    s, H, _ = validate_match(four, four)
    check('T08', 'four point pairs fail the > 4 gate', s == 'TOO_FEW_MATCHES' and H is None, s)
    same = [(50.0, 50.0)] * 10
    s, H, _ = validate_match(same, same)
    check('T09', 'identical points are not accepted', s != 'ACCEPTED' and H is None, s)
    line = [(5.0 * i, 2.0 * i) for i in range(80)]
    s, H, _ = validate_match(line, line)
    check('T10', 'collinear points are not accepted', s != 'ACCEPTED' and H is None, s)
    check('T11', 'collapsed quadrilateral is rejected', calc_homography((320, 240), [(0, 0)] * 4) is None)

    quad12 = np.float32([[120, 80], [500, 120], [470, 400], [150, 380]])
    fs12, os12 = (640, 480), (320, 240)
    H2 = calc_homography(os12, quad12)
    mask = generate_mask(os12, fs12, H2) if H2 is not None else None
    f12 = np.full((fs12[1], fs12[0], 3), 50, np.uint8)
    ok_c, _ = composite_overlay(f12, np.full((os12[1], os12[0], 3), (0, 0, 255), np.uint8), quad12)
    exp = quad_mask(fs12, quad12) > 0
    m1 = mask[:, :, 0] > 0
    iou = np.logical_and(m1, exp).sum() / max(1, np.logical_or(m1, exp).sum())
    inner = cv2.erode(exp.astype(np.uint8), None, iterations=2) > 0
    outer = cv2.dilate(exp.astype(np.uint8), None, iterations=2) > 0
    is_red = np.all(f12 == (0, 0, 255), axis=2)
    is_bg = np.all(f12 == 50, axis=2)
    inside_wrong = int(np.sum(inner & ~is_red))
    outside_wrong = int(np.sum(~outer & ~is_bg))
    check('T12', 'mask and overlay are aligned with the target quadrilateral',
          H2 is not None and ok_c and iou >= 0.98 and inside_wrong == 0 and outside_wrong == 0,
          'IoU=%.4f inside_wrong=%d outside_wrong=%d' % (iou, inside_wrong, outside_wrong))
    cv2.imwrite(os.path.join(out, 'ar_T12_mask.png'), mask)
    cv2.imwrite(os.path.join(out, 'ar_T12_composited.png'), f12)

    f13 = frame_t06.copy()
    r = match_frame(ref, f13, sift, bf)
    placed, mask13 = composite_overlay(f13, np.full((180, 320, 3), (0, 200, 0), np.uint8), r['corners']) \
        if r['status'] == 'ACCEPTED' else (False, None)
    inner13 = cv2.erode(quad_mask(FRAME_SIZE, QUAD), None, iterations=3) > 0
    cover = np.sum(inner13 & np.all(f13 == (0, 200, 0), axis=2)) / max(1, inner13.sum())
    check('T13', 'end to end: overlay covers >= 95 % of the target', placed and cover >= 0.95, 'cover=%.4f' % cover)

    # ---- result images: one perspective case ----
    f_vis = frame_t06.copy()
    rr = match_frame(ref, f_vis, sift, bf)
    composite_overlay(f_vis, overlay_frame(0), rr['corners'])
    cv2.polylines(f_vis, [np.round(rr['corners']).astype(np.int32)], True, (0, 255, 255), 2, cv2.LINE_AA)
    cv2.imwrite(os.path.join(out, 'ar_reference.png'), ref_img)
    cv2.imwrite(os.path.join(out, 'ar_frame_perspective.png'), frame_t06)
    cv2.imwrite(os.path.join(out, 'ar_result_perspective.png'), f_vis)
    cv2.imwrite(os.path.join(out, 'ar_frame_no_target.png'), other)

    # ---- sequence: target moved by known transforms, two frames without it ----
    seq_dir = os.path.join(out, 'sequence')
    os.makedirs(seq_dir, exist_ok=True)
    rows, tiles = [], []
    cx, cy = FRAME_SIZE[0] / 2, FRAME_SIZE[1] / 2
    poses = [(0, 1.0, 0, 0, 0), (10, 1.1, -60, 20, 0.0004), (-15, 0.9, 80, -30, -0.0003), (25, 1.2, 0, 40, 0.0005),
             None, (-30, 1.0, -100, 10, 0.0002), (5, 0.7, 120, 60, -0.0004), None, (40, 1.05, 20, -40, 0.0006),
             (-5, 1.3, -40, 0, 0.0)]
    for i, pose in enumerate(poses):
        if pose is None:
            fr = cv2.cvtColor(make_texture(FRAME_SIZE, 100 + i), cv2.COLOR_GRAY2BGR)
            true_quad = None
        else:
            ang, sc, tx, ty, persp = pose
            base = rect_corners(REF_SIZE) - np.float32([REF_SIZE[0] / 2, REF_SIZE[1] / 2])
            c, s_ = np.cos(np.radians(ang)), np.sin(np.radians(ang))
            q = (base @ np.float32([[c, s_], [-s_, c]])) * sc
            q[:, 0] *= 1 + persp * q[:, 1]
            true_quad = (q + np.float32([cx + tx, cy + ty])).astype(np.float32)
            fr = place_with_perspective(ref_img, FRAME_SIZE, true_quad, 90)
        rr = match_frame(ref, fr, sift, bf)
        comp = False
        if rr['status'] == 'ACCEPTED':
            comp, _ = composite_overlay(fr, overlay_frame(i), rr['corners'])
        err = float(np.max(np.linalg.norm(rr['corners'] - true_quad, axis=1))) \
            if (rr['corners'] is not None and true_quad is not None) else ''
        expected = 'ACCEPTED' if true_quad is not None else 'NOT_ACCEPTED'
        ok = (rr['status'] == 'ACCEPTED') == (true_quad is not None) and (err == '' or err <= 2.0)
        rows.append((i, 'target' if true_quad is not None else 'no target', expected, rr['status'], rr['kps'],
                     rr['good'], rr['inliers'], int(comp), '' if err == '' else '%.3f' % err, 'PASS' if ok else 'FAIL'))
        cv2.imwrite(os.path.join(seq_dir, 'frame_%03d.png' % i), fr)
        tiles.append(label(fit(fr, 320), '%d: %s' % (i, rr['status'])))
    seq_ok = all(r[-1] == 'PASS' for r in rows)
    check('S01', 'sequence of 10 frames: 8 targets accepted (<= 2 px), 2 without target rejected', seq_ok,
          '%d/%d frames as expected' % (sum(r[-1] == 'PASS' for r in rows), len(rows)))
    with open(os.path.join(out, 'ar_sequence_results.csv'), 'w', newline='') as f:
        w = csv.writer(f)
        w.writerow(['frame', 'content', 'expected', 'status', 'frame_keypoints', 'good_matches', 'inliers',
                    'composited', 'max_corner_err_px', 'result'])
        w.writerows(rows)
    th = max(t.shape[0] for t in tiles)
    tiles = [cv2.copyMakeBorder(t, 0, th - t.shape[0], 0, 0, cv2.BORDER_CONSTANT) for t in tiles]
    sheet = np.vstack([np.hstack(tiles[0:5]), np.hstack(tiles[5:10])])
    cv2.imwrite(os.path.join(out, 'ar_sequence_contact_sheet.png'), sheet)

    top = np.hstack([label(fit(cv2.cvtColor(ref_img, cv2.COLOR_GRAY2BGR)), 'reference (synthetic)'),
                     label(fit(frame_t06), 'frame: known perspective')])
    bottom = np.hstack([label(fit(f_vis), 'result: overlay placed'), label(fit(other), 'frame without target')])
    w0 = max(top.shape[1], bottom.shape[1])
    sheet2 = np.vstack([cv2.copyMakeBorder(top, 0, 0, 0, w0 - top.shape[1], cv2.BORDER_CONSTANT),
                        cv2.copyMakeBorder(bottom, 0, max(0, top.shape[0] - bottom.shape[0]), 0, w0 - bottom.shape[1],
                                           cv2.BORDER_CONSTANT)])
    cv2.putText(sheet2, '2026 synthetic reproduction - Python reference check, not a 2023 run',
                (8, sheet2.shape[0] - 10), cv2.FONT_HERSHEY_SIMPLEX, 0.55, (0, 255, 255), 1, cv2.LINE_AA)
    cv2.imwrite(os.path.join(out, 'ar_contact_sheet.png'), sheet2)

    with open(os.path.join(out, 'ar_reference_check_results.csv'), 'w', newline='') as f:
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
