# =============================================================================
# xyxy_to_xywh.excerpt.py  (2026 portfolio header; the code below is from 2023)
#
# EXCERPT. Source: util/tools.py, lines 171-190, of the YOLOv3 PyTorch training code used in
#   the course (2023). The lines are unchanged.
# Own work: the whole function. It turns box corners into the normalised "cx cy w h" string of
#   a YOLO label line. The automatic labelling block in write_yolo_labels.excerpt.py calls it.
# Not included: the rest of tools.py and the base repository. That repository has no license
#   file, so none of its code is redistributed here.
# =============================================================================
def xyxy_to_xywh(xyxy, width, height):
    centerX = (xyxy[0] + xyxy[2]) / 2.0
    centerX_norm = centerX / width
    centerX_str = str(round(centerX_norm, 3))

    centerY = (xyxy[1] + xyxy[3]) / 2.0
    centerY_norm = centerY / height
    centerY_str = str(round(centerY_norm, 3))

    bBoxW = max(0, xyxy[2] - xyxy[0]) * 1.0
    bBoxW_norm = bBoxW / width
    bBoxW_str = str(round(bBoxW_norm, 3))

    bBoxH = max(0, xyxy[3] - xyxy[1]) * 1.0
    bBoxH_norm = bBoxH / height
    bBoxH_str = str(round(bBoxH_norm, 3))

    label_str =  centerX_str + " " + centerY_str + " " + bBoxW_str + " " + bBoxH_str

    return label_str
