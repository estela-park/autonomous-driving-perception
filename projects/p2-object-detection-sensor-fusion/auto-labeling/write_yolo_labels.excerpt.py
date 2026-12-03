# =============================================================================
# write_yolo_labels.excerpt.py  (2026 portfolio header; the code below is from 2023)
#
# EXCERPT - not a runnable file. The original indentation is kept.
# Source: demo/demo.py, lines 97-112, inside AutoLabel.run() (YOLOv3 training code used in the
#   course, 2023). The lines are unchanged.
# Own work: this block. For every image it writes one YOLO-format line
#   "<class> <cx> <cy> <w> <h>" per kept detection (608 x 608 input), so that people can
#   correct draft labels instead of drawing every box.
# Not included: the rest of AutoLabel (it reuses the structure of the base repository's Demo
#   class), the auto_label() entry point in main.py and the base repository itself, which has
#   no license file. Names used below and defined in the surrounding code: num_batch, i, b,
#   ann_path, final_box_list, width and height. xyxy_to_xywh() is the author's own function;
#   it is shown in xyxy_to_xywh.excerpt.py.
# See ../README.md.
# =============================================================================
                    ## DELETE BELOW CODES WHEN ERR OCCURS ##
                    img_idx = num_batch*i + b
                    print(img_idx + 1, "th image is being inferenced")
                    # print("DEBUGGING annotation will be saved as", ann_path)
                    print("the number of Bounding Box auto-labeled:", len(final_box_list))
                    # print("DEBUGGING detection type:", type(final_box_list[-1]))
                    # print("DEBUGGING inference format:", final_box_list[-1].shape)
                    
                    with open(ann_path, 'w') as f:
                        for box in final_box_list:
                            # box == [x1, y1, x2, y2, objectness, cls_number]
                            xyxy = (int(box[0].item()), int(box[1].item()), int(box[2].item()), int(box[3].item()))
                            str_bbox = xyxy_to_xywh(xyxy, width, height)
                            str_infer = str(int(box[-1])) + " " + str_bbox + "\n"
                            f.write(str_infer)
                    ## DELETE ABOVE CODES WHEN ERR OCCURS ##
