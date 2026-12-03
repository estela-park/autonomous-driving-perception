# nuScenes label tools (historical, June 2023)

[Portfolio home](../../README.md)

> **Status: Historical Scripts · Not Run.** Kept as written in 2023. Python 3 problems are documented
> below and not fixed. A Python 3 version would be a separate, labelled 2026 reproduction.

Five small Python scripts I wrote in June 2023, during the deep-learning unit of the Dev-Course, before
P2. They prepare nuScenes front-camera 2D boxes as YOLO-format labels, and they make copies of label
files with some class IDs deliberately changed.

> **Historical snapshot.** The scripts in [`historical/`](historical/) are kept as they were in 2023. The
> only change is that the account name in hard-coded paths was replaced with `user`. Known errors are
> listed below and are **not fixed**. They were not run for this repository, and **their outputs were
> never checked**. This page describes what the code does when read. It does not say what the outputs
> were used for, or what any experiment showed.

## Scripts

| Script | What the code does |
|---|---|
| [`trim_json.py`](historical/trim_json.py) | Reads nuScenes `sample_data.json` (absolute path). Keeps the entries whose file name contains `CAM_FRONT`. Writes `(filename, sample_data_token)` pairs to `sample_data_front_only.json` in the working directory. |
| [`extract_images.py`](historical/extract_images.py) | Reads `filename.csv` from the working directory. Copies each listed `.jpg` from `nuscenes/images_raw/` to `nuscenes/images/` and reports missing files. |
| [`parsing.py`](historical/parsing.py) | Converts boxes to YOLO labels (see below). Reads `filename.csv` and `obj_ann.csv` and writes one `.txt` per image to `nuscenes/labels/`. |
| [`mislabel_nus.py`](historical/mislabel_nus.py) | Same conversion as `parsing.py` (the functions are duplicated), with a class-ID change for some objects. Writes to `nuscenes/labels_corrupted/`. |
| [`mislabel_kit.py`](historical/mislabel_kit.py) | Reads every label file in one folder. Applies the same kind of class-ID change line by line, and writes the files to a second folder (both absolute paths). |

The CSV files were exported from nuScenes tables beforehand. That export step is not part of these
scripts.

## Conversion (`parsing.py`)

- **Class mapping** (`align_nus2kitti`): nuScenes category names map to eight KITTI-style classes, with
  IDs from the `categoryID` enum.

  | ID | Class | nuScenes categories mapped to it |
  |---|---|---|
  | 0 | car | `vehicle.car`, `vehicle.emergency.police` |
  | 1 | van | `vehicle.bus.bendy`, `vehicle.bus.rigid`, `vehicle.emergency.ambulance` |
  | 2 | truck | `vehicle.construction`, `vehicle.trailer`, `vehicle.truck` |
  | 3 | pedestrian | `human.*` except the three below |
  | 4 | sitter | (none) |
  | 5 | cyclist | `human.pedestrian.personal_mobility`, `.stroller`, `.wheelchair`; `vehicle.bicycle`, `vehicle.motorcycle` |
  | 6 | tram | (none) |
  | 7 | misc | every other vehicle and every non-human, non-vehicle category |

- **Boxes:** each `x1, y1, x2, y2` box becomes a normalised YOLO line `class cx cy w h`, using the nuScenes
  camera size 1600 × 900.
- **Join:** for every image row, the script scans all annotation rows and keeps those with the same
  `sample_data_token`.

## Class-ID change (`mislabel_nus.py`, `mislabel_kit.py`)

- `mislabel_nus.py` counts the objects of each image. For every 13th object in that image it writes
  `(id + 1) mod 8` instead of the mapped class ID. The counter restarts for each image, so images with
  fewer than 13 objects are unchanged.
- `mislabel_kit.py` counts label lines across all files in the folder, without restarting. Every 13th
  line gets `(id + 1) mod 8`.

What these noisy label sets were used for, and any training result with them, is not recorded and is not
claimed.

## Known errors and limits (kept as in 2023)

| Where | Issue |
|---|---|
| `parsing.py`, `mislabel_nus.py` (line 69) | `int(filter(str.isdigit, st))` raises `TypeError` under Python 3, where `filter` returns an iterator. Under Python 2 it would also drop `.` and `-`, so a value such as `12.5` would become `125`. |
| `parsing.py` (line 107), `mislabel_nus.py` (line 102) | The existence check tests `filename` instead of `filepath`, so it does not see the output file. |
| all except `extract_images.py` | Hard-coded absolute input paths, now shown as `/home/user/...`. |
| `mislabel_kit.py` | The output files are never closed explicitly. The 13-line counter runs across files. |
| `parsing.py`, `mislabel_nus.py` | Duplicated functions. Nested `iterrows()` loops over two tables (slow for large tables). |
| `parsing.py` | `read_cls()` is defined but not used. Classes 4 (sitter) and 6 (tram) are never produced. |
| `parsing.py`, `mislabel_nus.py` (line 69) | Even under Python 2, `filter(str.isdigit, …)` also drops a leading `-`, so a negative coordinate would become positive. Boxes are not clipped to the image, and a zero-width or zero-height box is written as it is. |
| `mislabel_nus.py`, `mislabel_kit.py` | `(id + 1) mod 8` turns pedestrian (3) into sitter (4) and cyclist (5) into tram (6). Those two IDs never appear in clean labels, so the changed lines are easy to spot. |
| `mislabel_kit.py` | Files are visited in `os.listdir` order, which is not fixed. Which lines become every 13th line therefore depends on the file system. A blank line on a 13th position would raise `ValueError`. |
| `trim_json.py` | A file name without `__` raises `IndexError`. CAM_FRONT sweeps (non-key frames) are kept as well, because `is_key_frame` is not checked. |
| `parsing.py`, `mislabel_nus.py`, `extract_images.py` | The first CSV row is always skipped as a header (`index == 0`). Without a header line, the first image would be lost. |

## Data

No nuScenes or KITTI data, exported CSV/JSON tables, images or generated labels are included. The
nuScenes and KITTI terms of use apply to anyone who runs these scripts on their own copy of the data.

[Portfolio home](../../README.md)
