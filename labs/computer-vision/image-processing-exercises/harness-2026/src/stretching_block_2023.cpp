// stretching_block_2023.cpp - 2026 wrapper that compiles the unchanged 2023 histogram_stretching_mod().
#include <cstdio>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include <opencv2/core.hpp>

#include "historical_blocks.hpp"

namespace harness2026 {

std::vector<float> calcGrayHist2026(const cv::Mat& src)
{
    std::vector<float> hist(256, 0.f);
    if (src.empty()) return hist;
    CV_Assert(src.type() == CV_8UC1);
    for (int y = 0; y < src.rows; ++y) {
        const uchar* p = src.ptr<uchar>(y);
        for (int x = 0; x < src.cols; ++x) hist[p[x]] += 1.f;
    }
    return hist;
}

namespace historical2023 {
using namespace cv;   // the 2023 function uses unqualified OpenCV names
using namespace std;  // ... and unqualified vector, cout, endl

// The 2023 function calls calcGrayHist(); this 2026 stand-in replaces the lecture code.
inline vector<float> calcGrayHist(const Mat& src) { return calcGrayHist2026(src); }

// ---- 2023 function, unchanged (with its 2026 comment header), pasted in by the preprocessor ----
#include "../../percentile-stretching/src/histogram_stretching_mod.excerpt.cpp"
// ---- end of 2023 function ----
}  // namespace historical2023

StretchResult stretchBlock2023(const cv::Mat& src)
{
    StretchResult r;
    std::ostringstream captured;
    std::streambuf* previous = std::cout.rdbuf(captured.rdbuf());
    try {
        historical2023::histogram_stretching_mod(src, r.dst);
    } catch (...) {
        std::cout.rdbuf(previous);
        throw;
    }
    std::cout.rdbuf(previous);
    r.printed = captured.str();
    if (std::sscanf(r.printed.c_str(), "gmin: %d, gmax: %d", &r.gmin, &r.gmax) != 2) {
        r.gmin = r.gmax = -1;
    }
    return r;
}

}  // namespace harness2026
