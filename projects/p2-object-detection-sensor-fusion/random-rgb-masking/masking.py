# =============================================================================
# masking.py  (2026 portfolio header; everything below the closing line is the 2023 file, unchanged)
#
# Random RGB pixel masking for YOLO training data. P2, June 2023. Proposed and written by the
#   repository author; this is the author's own working copy of the script.
# What it does: for every image listed in <data_dir>/ImageSets/<imgset>, each box of class 7
#   ("masking") in the YOLO label file is filled with random RGB pixels and removed from the
#   label file; all other labels are kept. Output: <output_dir>/<name>.png and <name>.txt.
# Usage: python masking.py --data_dir <dir> --imgset all.txt --output_dir <dir>
#   (expects <data_dir>/JPEGImages/<name>.png and <data_dir>/Annotations/<name>.txt)
# Known limits kept as is: the random colours are not seeded; box corners are truncated with
#   int(); the argparse description still reads "MNIST"; "from ast import parse" is unused.
# Not claimed: any accuracy gain from masking. No measurement of one exists.
# =============================================================================
from ast import parse
import numpy as np
import sys, os
from PIL import Image
import argparse
import random

def random_color_box(width, height):
    mask_img = list()
    colors = list()
    for h in range(height):
        for w in range(width):
            r = random.randint(0, 255)
            g = random.randint(0, 255)
            b = random.randint(0, 255)

            colors.append((r, g, b))

        mask_img.append(colors)
        colors = list()

    mask_numpy = np.array(mask_img)
    return mask_numpy


def parse_args():
    parser = argparse.ArgumentParser(description="MNIST")
    parser.add_argument('--data_dir', dest='data_dir', help="data directory",
                        default=None, type=str)
    parser.add_argument("--imgset", dest='imgset', help='imageset',
                        default='all.txt', type=str)
    parser.add_argument('--output_dir', dest='output_dir', help="output directory",
                        default='./output', type=str)
    if len(sys.argv) == 1:
        parser.print_help()
        sys.exit()
    args = parser.parse_args()
    return args

def mask(img_path, img_name, box_path):
    img = Image.open(img_path)
    
    normal_box = []
    mask_box = []
    with open(box_path, 'r') as f:
        lines = f.readlines()
        for l in lines:
            _l = l.replace('\n','')
            box_data = _l.split(" ")
            if box_data[0] == '7':
                mask_box += [[float(b) for b in box_data[1:]]]
            else:
                normal_box += [l]

    img_wh = img.size

    if len(mask_box) == 0:
        img.save(args.output_dir + "/" + img_name + ".png")
        with open(args.output_dir + "/" + img_name + ".txt", 'w') as f:
            for n in normal_box:
                f.write(n)
        return

    for m in mask_box:
        #xywh to xyxy
        cx = m[0]
        cy = m[1]
        w = int(m[2] * img.size[0])
        h = int(m[3] * img.size[1])
        m[0] = int((cx - m[2]/2) * img.size[0])
        m[1] = int((cy - m[3]/2) * img.size[1])
        m[2] = int((cx + m[2]/2) * img.size[0])
        m[3] = int((cy + m[3]/2) * img.size[1])
        
        # uniform gray mask
        # mask_img = Image.new(mode="RGB", size=(w,h), color=(128,128,128))
        
        # colorful mask
        mask_numpy = random_color_box(w, h)
        mask_img = Image.fromarray(mask_numpy.astype(np.uint8))

        img.paste(mask_img, (m[0],m[1]))
    img.save(args.output_dir + "/" + img_name + ".png")
    with open(args.output_dir + "/" + img_name + ".txt", 'w') as f:
        for n in normal_box:
            f.write(n)
    return

def main():
    imgset = args.data_dir + "/ImageSets/" + args.imgset
    img_folder = args.data_dir + "/JPEGImages/"
    anno_folder = args.data_dir + "/Annotations/"
    
    img_name = []
    img_list = []
    anno_list = []
    with open(imgset, 'r') as f:
        lines = f.readlines()
        for l in lines:
            img_name += [l.replace("\n", "")]
            img_list += [img_folder + l.replace("\n", ".png")]
            anno_list += [anno_folder + l.replace("\n", ".txt")]
    
    for i, (img, name, anno) in enumerate(zip(img_list, img_name, anno_list)):
        print(i, img, anno)
        mask(img, name, anno)
    

if __name__ == "__main__":
    args = parse_args()
    
    if not os.path.isdir(args.output_dir):
        os.mkdir(args.output_dir)
    main()