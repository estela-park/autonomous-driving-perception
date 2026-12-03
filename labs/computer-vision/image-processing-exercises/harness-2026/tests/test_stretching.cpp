// test_stretching.cpp - 2026 tests for the unchanged 2023 histogram_stretching_mod() (synthetic images).
// "Characterization" checks record what the unguarded 2023 code does; they are not claims of correctness.
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <set>
#include <string>
#include <vector>

#include <opencv2/core.hpp>

#include "../src/historical_blocks.hpp"

namespace {

int g_failures = 0;

void check(bool ok, const std::string& name, const std::string& detail = "")
{
    std::cout << (ok ? "PASS " : "FAIL ") << name;
    if (!detail.empty()) std::cout << "  (" << detail << ")";
    std::cout << "\n";
    if (!ok) ++g_failures;
}

std::string gm(const harness2026::StretchResult& r)
{
    return "gmin=" + std::to_string(r.gmin) + " gmax=" + std::to_string(r.gmax);
}

// 100 x 100 image cycling through the levels lo..hi.
cv::Mat cycling(int lo, int hi)
{
    cv::Mat m(100, 100, CV_8UC1);
    for (int i = 0; i < m.rows * m.cols; ++i) m.data[i] = static_cast<uchar>(lo + i % (hi - lo + 1));
    return m;
}

// Largest difference to round((v - gmin) * 255 / (gmax - gmin)), clipped to [0, 255].
int maxMappingError(const cv::Mat& src, const harness2026::StretchResult& r)
{
    int worst = 0;
    for (int i = 0; i < src.rows * src.cols; ++i) {
        double e = (src.data[i] - r.gmin) * 255.0 / (r.gmax - r.gmin);
        e = std::min(255.0, std::max(0.0, std::round(e)));
        worst = std::max(worst, std::abs(static_cast<int>(e) - static_cast<int>(r.dst.data[i])));
    }
    return worst;
}

bool nonDecreasing(const cv::Mat& src, const cv::Mat& dst)
{
    int prevOut = -1;
    for (int v = 0; v < 256; ++v) {
        for (int i = 0; i < src.rows * src.cols; ++i) {
            if (src.data[i] == v) {
                if (dst.data[i] < prevOut) return false;
                prevOut = dst.data[i];
                break;
            }
        }
    }
    return true;
}

}  // namespace

int main()
{
    // H01: narrow range 100..150 is stretched to the full range.
    {
        const cv::Mat src = cycling(100, 150);
        const auto r = harness2026::stretchBlock2023(src);
        double lo = 0, hi = 0;
        cv::minMaxLoc(r.dst, &lo, &hi);
        check(r.gmin == 100 && r.gmax == 150 && lo == 0 && hi == 255 && maxMappingError(src, r) <= 1 &&
                  nonDecreasing(src, r.dst),
              "H01 narrow range is stretched to 0..255, monotonic", gm(r));
    }
    // H02: 0.5 % dark and 0.5 % bright outliers are ignored.
    {
        cv::Mat src = cycling(100, 150);
        for (int i = 0; i < 50; ++i) src.data[i * 2] = 0;
        for (int i = 0; i < 50; ++i) src.data[i * 2 + 1] = 255;
        const auto r = harness2026::stretchBlock2023(src);
        check(r.gmin >= 100 && r.gmax <= 150 && maxMappingError(src, r) <= 1, "H02 0.5 % outliers are ignored", gm(r));
    }
    // H03 (characterization): exactly 1 % at level 0 reaches the threshold, so gmin stays 0.
    {
        cv::Mat src = cycling(100, 150);
        for (int i = 0; i < 100; ++i) src.data[i] = 0;
        const auto r = harness2026::stretchBlock2023(src);
        check(r.gmin == 0, "H03 characterization: 1 % outliers at 0 are not excluded (s >= ratio)", gm(r));
    }
    // H04 (characterization): a constant image gives gmin == gmax, a division by zero.
    {
        const cv::Mat src(100, 100, CV_8UC1, cv::Scalar(128));
        const auto r = harness2026::stretchBlock2023(src);
        std::set<int> values;
        for (int i = 0; i < r.dst.rows * r.dst.cols; ++i) values.insert(r.dst.data[i]);
        std::string v;
        for (int x : values) v += std::to_string(x) + " ";
        check(r.gmin == 128 && r.gmax == 128 && !r.dst.empty(),
              "H04 characterization: constant image, gmax - gmin = 0 (output recorded)",
              gm(r) + " output values: " + v);
    }
    // H05: an empty image does not throw and gives an empty result.
    {
        bool threw = false;
        harness2026::StretchResult r;
        try {
            r = harness2026::stretchBlock2023(cv::Mat());
        } catch (const cv::Exception&) {
            threw = true;
        }
        check(!threw && r.dst.empty(), "H05 empty image", threw ? "threw" : gm(r));
    }
    // H06 (characterization): fewer than 100 pixels make ratio 0, so the image is not stretched.
    {
        cv::Mat src(9, 9, CV_8UC1);
        for (int i = 0; i < 81; ++i) src.data[i] = static_cast<uchar>(100 + i % 20);
        const auto r = harness2026::stretchBlock2023(src);
        check(r.gmin == 0 && r.gmax == 255 && cv::countNonZero(src != r.dst) == 0,
              "H06 characterization: under 100 pixels -> ratio 0 -> no stretching", gm(r));
    }
    // H07 (characterization): an all-255 image never reaches the threshold in the gmin loop (stops at 254).
    {
        const cv::Mat src(100, 100, CV_8UC1, cv::Scalar(255));
        const auto r = harness2026::stretchBlock2023(src);
        check(r.gmin == 0 && r.gmax == 255, "H07 characterization: gmin keeps its default 0 for an all-255 image", gm(r));
    }
    std::cout << (g_failures == 0 ? "ALL PASSED" : "FAILURES: " + std::to_string(g_failures)) << "\n";
    return g_failures == 0 ? 0 : 1;
}
