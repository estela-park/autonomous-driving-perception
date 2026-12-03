import os
import json

def read_sample_data():
    with open('/home/user/autoDriving/workspace/dl_project/sample_data.json') as f:
        data = json.load(f)

    sampleList = list()
    for datum in data:
        dt = dict(datum)
        sampleList.append((dt['token'], dt['filename'].split('/')[-1]))

    return sampleList


def trim_json(wholeList):
    filepath = os.path.join(os.getcwd(), "sample_data_front_only.json")
    with open(filepath, "w") as f:
        json_list = list()
        for img in wholeList:
            if img[1].split('__')[1] == "CAM_FRONT":
                datum = {"filename": img[1], "sample_data_token": img[0]}
                json_list.append(datum)
        json.dump(json_list, f)


if __name__ == '__main__':
    smpList = read_sample_data()
    print(len(smpList))
    trim_json(smpList)