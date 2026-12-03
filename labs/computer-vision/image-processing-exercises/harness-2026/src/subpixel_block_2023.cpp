// subpixel_block_2023.cpp - 2026 wrapper that compiles the unchanged 2023 sub-pixel block.
#include <vector>

#include <opencv2/core.hpp>

#include "historical_blocks.hpp"

namespace harness2026 {

bool extremaAwayFromEdges(const cv::Mat& roi, const cv::Point& maxloc, const cv::Point& minloc)
{
    if (roi.empty() || roi.rows != 1 || roi.type() != CV_32F) return false;
    const int last = roi.cols - 2;
    return maxloc.x >= 1 && maxloc.x <= last && minloc.x >= 1 && minloc.x <= last;
}

void subpixelBlock2023(const cv::Mat& roi, const cv::Point& maxloc, double maxv, const cv::Point& minloc,
                       double minv, int y2, std::vector<cv::Point2f>& pts)
{
    using namespace cv;  // the 2023 lines use unqualified OpenCV names
    // ---- 2023 lines, unchanged (with their 2026 comment header), pasted in by the preprocessor ----
#include "../../subpixel-edge-detection/src/subpixel_interpolation.excerpt.cpp"
    // ---- end of 2023 lines ----
}

}  // namespace harness2026
