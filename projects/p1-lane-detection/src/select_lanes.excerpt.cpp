// =============================================================================
// select_lanes.excerpt.cpp  (2026 portfolio header; the code below is from 2023)
//
// EXCERPT - not a standalone or compilable file.
// Source: HoughTransformCustom1.cpp, lines 89-195: HoughTransformCustom1<PREC>::selectLanes().
//   P1 lane detection (ROS1, Xycar), committed 2023-05-11. The lines are unchanged.
// Own work (PERSONAL_IMPLEMENTATION): this whole function.
// Not included: the rest of the file and the class header. They are built on a course
//   template that is not redistributed here. Members used below (mROIStartHeight, mROIHeight,
//   mImageWidth, mLiDARLeft, mLiDARRight, mLiDARStart) are declared in that header.
// Known limits kept as is: cv::CV_8UC1 on two lines may not compile; for each side the last
//   matching component wins; there is no guard for a frame with no contours.
// See ../README.md.
// =============================================================================
template <typename PREC>
std::pair<cv::Mat, cv::Mat> HoughTransformCustom1<PREC>::selectLanes(const cv::Mat& image)
{
    cv::Mat grayImage;
    cv::cvtColor(image, grayImage, cv::COLOR_BGR2GRAY);

    // Filtering
    cv::Mat filteredImage;
    cv::GaussianBlur(grayImage, filteredImage, cv::Size(), 1.0);

    // RoI
    cv::Mat crop = filteredImage(cv::Rect(0, mROIStartHeight, mImageWidth, mROIHeight));

    // Masking
    cv::rectangle(filteredImage, cv::Rect(mLiDARLeft, mLiDARStart ,mLiDARRight - mLiDARLeft, 24), cv::Scalar(255, 255, 255), -1);

    // Binarization
    cv::Mat dst;
    double th = cv::threshold(crop, dst, 0, 255, cv::THRESH_BINARY_INV | cv::THRESH_OTSU);

    // Closing
    cv::Mat dst_closed;
    cv::morphologyEx(dst, dst_closed, cv::MORPH_CLOSE, cv::Mat());

    // getting objs
    cv::Mat objs, stats, centroids;
    int cnt = cv::connectedComponentsWithStats(dst_closed, objs, stats, centroids);

    // selection based on size, centroid
    // cv::Mat dst_marked;
    // cvtColor(dst_closed, dst_marked, cv::COLOR_GRAY2BGR);

    std::vector<int32_t> left(4, -1);
    std::vector<int32_t> right(4, -1);

    for (int i = 1; i < cnt; i++) {
        int* p = stats.ptr<int>(i);
        float* ctP = centroids.ptr<float>(i);

        // objs too small
        if (p[4] < 800) continue;

        // opting out objects on the floor between lanes
        if (p[0] > mLiDARLeft - 35 && p[0] + p[2] < mLiDARRight + 35) continue;

        // selecting based on location
        if ((static_cast<int>(p[0] + p[2]/2 + 0.5f) < 100 && p[4] < 2000) || (static_cast<int>(p[0] + p[2]/2 + 0.5f) >= 100 && static_cast<int>(p[0] + p[2]/2 + 0.5f) <= 220)) {
            left[0] = p[0];
            left[1] = p[1];
            left[2] = p[2];
            left[3] = p[3];
        }
        else if ((static_cast<int>(p[0] + p[2]/2 + 0.5f) > 540 && p[4] < 2000) || (static_cast<int>(p[0] + p[2]/2 + 0.5f) <= 540 && static_cast<int>(p[0] + p[2]/2 + 0.5f) >= 420)){
            right[0] = p[0];
            right[1] = p[1];
            right[2] = p[2];
            right[3] = p[3];
        }
        else {
            if(p[0] < 200 && p[0] + p[2] < 540) {
                left[0] = p[0];
                left[1] = p[1];
                left[2] = p[2];
                left[3] = p[3];
            }
            else if (p[0] + p[2] > 440 && p[0] > 100) {
                right[0] = p[0];
                right[1] = p[1];
                right[2] = p[2];
                right[3] = p[3];
            }
            else continue;
        }
    }

    cv::Mat dst_contour_row = cv::Mat::zeros(dst_closed.rows, dst_closed.cols, CV_8UC1);
    cv::Mat leftLane = cv::Mat::zeros(image.rows, image.cols, cv::CV_8UC1);
    cv::Mat rightLane = cv::Mat::zeros(image.rows, image.cols, cv::CV_8UC1);
    std::vector<std::vector<cv::Point>> contours;
    std::vector<cv::Vec4i> hierarchy;

    // Drawing contours
    cv::findContours(dst_closed, contours, hierarchy, cv::RETR_LIST, cv::CHAIN_APPROX_NONE);

    for (int idx = 0; idx >= 0; idx = hierarchy[idx][0]) {
        cv::drawContours(dst_contour_row, contours, idx, cv::Scalar(255), 2, cv::LINE_8, hierarchy);
    }

    // Copying only lane contours
    if (left[0] != -1) {
        for (int y = left[1] ; y < left[1] + left[3]; y++){
            for (int x = left[0]; x < left[0] + left[2]; x++){
                if (dst_contour_row.at<uchar>(y, x) != 0) leftLane.at<uchar>(y + mROIStartHeight, x) = 255;
            }
        }
    }

    if (right[0] != -1) {
        for (int y = right[1] ; y < right[1] + right[3]; y++){
            for (int x = right[0]; x < right[0] + right[2]; x++){
                if (dst_contour_row.at<uchar>(y, x) != 0) rightLane.at<uchar>(y + mROIStartHeight, x) = 255;
            }
        }
    }

    return {leftLane, rightLane};
}
