import pandas as pd
import os
from enum import Enum
import json


def read_cls():
    with open('/home/user/autoDriving/workspace/dl_project/category.json') as f:
        data = json.load(f)

    clsList = list()
    for datum in data:
        clsList.append(dict(datum)['name'])
    
    clsList = clsList[:24]
    return clsList


def align_nus2kitti(cls_str):
    cat1 = cls_str.split('.')[0]
    cat2 = cls_str.split('.')[-1]
    if cat1 == "human":
        if cat2 in ["personal_mobility", "stroller", "wheelchair"]:
            return "cyclist"
        else:
            return "pedestrian"
    elif cat1 == "vehicle":
        if cat2 in ["car", "police"]:
            return "car"
        elif cat2 in ["bendy", "rigid", "ambulance"]:
            return "van"
        elif cat2 in ["construction", "trailer", "truck"]:
            return "truck"
        elif cat2 in ["bicycle", "motorcycle"]:
            return "cyclist"
        else:
            return "misc"
    else: 
        return "misc"


class categoryID(Enum):
    # KITTI
    car = 0
    # car, emergency_police
    van = 1
    # bus, embulance
    truck = 2
    # vehicle.truck, vehicle.trailer, construction
    pedestrian = 3
    # pedestrian - cyclist
    sitter = 4
    # empty
    cyclist = 5
    # human.pedestrian.personal_mobility, stroller, wheelchair
    # vehicle.bicycle, motorcycle
    tram = 6
    # empty
    misc = 7
    # animal, driveable_surface, movable_object, bicycle_rack
    # ego

    # use as clsID[align_nus2kitti()].value

def xyxy_to_xywh(xyxy, width, height):
    lst = xyxy.split(',')
    new_lst = list()
    for st in lst:
        new_lst.append(int(filter(str.isdigit, st)))

    centerX = (new_lst[0] + new_lst[2]) / 2.0
    centerX_norm = centerX / width

    centerY = (new_lst[1] + new_lst[3]) / 2.0
    centerY_norm = centerY / height

    bBoxW = max(0, new_lst[2] - new_lst[0]) * 1.0
    bBoxW_norm = bBoxW / width

    bBoxH = max(0, new_lst[3] - new_lst[1]) * 1.0
    bBoxH_norm = bBoxH / height

    label_str = str(centerX_norm) + ' ' + str(centerY_norm) + ' ' + str(bBoxW_norm) + ' ' + str(bBoxH_norm)
    
    return label_str

def write_labels():
    # sample_data_token, filename, object_ann_token
    colnames = ["filename", "sample_data_token"]
    csv1 = pd.read_csv(os.path.join(os.getcwd(), 'filename.csv'), names=colnames, header=None)
    # (2000, 5)

    # object_ann_token, bbox, category_name
    colnames = ["cls", "bBox_xyxy", "sample_data_token"]
    csv2 = pd.read_csv(os.path.join(os.getcwd(), 'obj_ann.csv'), names=colnames, header=None)
    # (21230, 3)
 
    # with open(os.path.join(os.getcwd(), 'sample_data_front_only.json')) as f:
    #     data = json.load(f)

    for index, row in csv1.iterrows():
        if index==0:
            continue

        filename = row["filename"].split('.')[0] + '.txt'
        filepath = os.path.join(os.getcwd(), "nuscenes", "labels", filename)
        if os.path.exists(filename):
            f = open(filepath, "a")
        else:
            f = open(filepath, "w")

        for ann_index, ann_row in csv2.iterrows():
            if row['sample_data_token'] == ann_row['sample_data_token']:
                str_cls = str(categoryID[align_nus2kitti(ann_row['cls'])].value)

                # raw image 'width': 1600, 'height': 900
                str_bBox = xyxy_to_xywh(ann_row['bBox_xyxy'], 1600, 900)

                str_datum = str_cls + ' ' + str_bBox + '\n'
                f.write(str_datum)
            else:
                continue
        
        f.close()


if __name__ == '__main__':
    write_labels()