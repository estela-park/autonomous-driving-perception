import shutil
import pandas as pd
import os


colnames = ["filename", "sample_data_token"]
csv = pd.read_csv(os.path.join(os.getcwd(), 'filename.csv'), names=colnames, header=None)

for index, row in csv.iterrows():
    if index==0:
            continue
    filename = row["filename"].split('.')[0] + '.jpg'
    filepath_src = os.path.join(os.getcwd(), "nuscenes", "images_raw", filename)
    filepath_dst = os.path.join(os.getcwd(), "nuscenes", "images", filename)

    if not os.path.exists(filepath_src):
        print(filepath_src, 'is not found')
        continue

    shutil.copyfile(filepath_src, filepath_dst)