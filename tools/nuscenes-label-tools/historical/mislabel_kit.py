import os

fileList = os.listdir('/home/user/Downloads/labels_kit')

cnt = 0

for i in range(len(fileList)):
    filename = fileList[i]
    filepath_src = os.path.join('/home/user/Downloads/labels_kit', filename)
    filepath_dst = os.path.join('/home/user/Downloads/labels_corrupted', filename)

    with open(filepath_src, 'r') as f:
        newF = open(filepath_dst, 'w')
        while True:
            line = f.readline()
            if not line: break
            cnt += 1
            if cnt%13 == 0:
                linelist = line.split(' ')
                linelist[0] = str((int(linelist[0]) + 1)%8)
                newLine = ' '.join(linelist)
            else: newLine = line
            newF.write(newLine)
