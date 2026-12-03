// historical_blocks.hpp - 2026 test harness around the two unchanged 2023 excerpts.
// The excerpts are pasted into wrapper functions with #include, so the 2023 lines are compiled exactly
// as they are in ../../*/src/. Everything in this folder was written in 2026 with an AI coding
// assistant; it replaces course-provided code that is not included (no course code was copied).
// Built and run on 2026-12-02 in a local Docker container (see ../README.md).
#ifndef HARNESS2026_HISTORICAL_BLOCKS_HPP_
#define HARNESS2026_HISTORICAL_BLOCKS_HPP_

#include <string>
#include <vector>

#include <opencv2/core.hpp>

namespace harness2026 {

// --- sub-pixel edge refinement (2023 lines 90-111) ---
// Preconditions the 2023 lines do not check: roi is one row of CV_32F, and both extrema lie at
// least one column away from either end of the row.
bool extremaAwayFromEdges(const cv::Mat& roi, const cv::Point& maxloc, const cv::Point& minloc);

// Runs the 2023 block. Appends (refined max x, y2) and (refined min x, y2) to pts.
void subpixelBlock2023(const cv::Mat& roi, const cv::Point& maxloc, double maxv, const cv::Point& minloc,
                       double minv, int y2, std::vector<cv::Point2f>& pts);

// --- percentile stretching (2023 lines 49-82) ---
// 2026 stand-in for the lecture function calcGrayHist() (not included): 256 counts as floats.
std::vector<float> calcGrayHist2026(const cv::Mat& src);

struct StretchResult {
    cv::Mat dst;
    int gmin = -1;        // parsed from the line the 2023 function prints
    int gmax = -1;
    std::string printed;  // captured standard output of the 2023 function
};

// Runs the 2023 histogram_stretching_mod() on an 8-bit single-channel image.
StretchResult stretchBlock2023(const cv::Mat& src);

}  // namespace harness2026

#endif  // HARNESS2026_HISTORICAL_BLOCKS_HPP_
