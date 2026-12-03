// test_subpixel.cpp - 2026 tests for the unchanged 2023 sub-pixel block (synthetic profiles only).
// "Characterization" checks record what the unguarded 2023 lines do; they are not claims of correctness.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

#include <opencv2/imgproc.hpp>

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

// Runs minMaxLoc on the row (as the assignment code did) and then the 2023 block.
bool refine(const cv::Mat& roi, float& subMax, float& subMin, cv::Point* maxlocOut = nullptr)
{
    double minv = 0.0, maxv = 0.0;
    cv::Point minloc, maxloc;
    cv::minMaxLoc(roi, &minv, &maxv, &minloc, &maxloc);
    if (maxlocOut) *maxlocOut = maxloc;
    if (!harness2026::extremaAwayFromEdges(roi, maxloc, minloc)) return false;
    std::vector<cv::Point2f> pts;
    harness2026::subpixelBlock2023(roi, maxloc, maxv, minloc, minv, 0, pts);
    subMax = pts.at(0).x;
    subMin = pts.at(1).x;
    return true;
}

// S01: a parabola sampled at integer positions is recovered exactly (vertex at 10.3 and 30.7).
void testExactParabola()
{
    cv::Mat roi(1, 50, CV_32F, cv::Scalar(0));
    for (int x = 0; x < 50; ++x) {
        const double a = 50.0 - (x - 10.3) * (x - 10.3);
        const double b = 50.0 - (x - 30.7) * (x - 30.7);
        roi.at<float>(x) = static_cast<float>((a > 0 ? a : 0) - (b > 0 ? b : 0));
    }
    float mx = 0.f, mn = 0.f;
    const bool ok = refine(roi, mx, mn);
    check(ok && std::fabs(mx - 10.3f) < 1e-3f && std::fabs(mn - 30.7f) < 1e-3f, "S01 exact parabola vertex",
          "max=" + std::to_string(mx) + " min=" + std::to_string(mn));
}

// S02: symmetric neighbours give the integer position.
void testSymmetric()
{
    cv::Mat roi(1, 20, CV_32F, cv::Scalar(0));
    roi.at<float>(4) = 1.f; roi.at<float>(5) = 3.f; roi.at<float>(6) = 1.f;
    roi.at<float>(14) = -1.f; roi.at<float>(15) = -3.f; roi.at<float>(16) = -1.f;
    float mx = 0.f, mn = 0.f;
    const bool ok = refine(roi, mx, mn);
    check(ok && mx == 5.f && mn == 15.f, "S02 symmetric peak stays at the integer position",
          "max=" + std::to_string(mx) + " min=" + std::to_string(mn));
}

// S03: blurred step edges at known positions, through the same kind of pipeline as the assignment
// (Gaussian blur, horizontal Sobel, one row, minMaxLoc). Edge model: a step blurred by a Gaussian
// (sigma 1.2 px), sampled at pixel centres. (An area-sampled sharp step is not used: with it the
// parabola offset is exactly linear in the edge position, so the test would not show any bias.)
cv::Mat blurredEdgeRow(double up, double down)
{
    const double sigma = 1.2;
    auto phi = [](double z) { return 0.5 * std::erfc(-z / std::sqrt(2.0)); };
    cv::Mat img(15, 200, CV_32F);
    for (int x = 0; x < 200; ++x) {
        const float v = static_cast<float>(50.0 + 150.0 * (phi((x - up) / sigma) - phi((x - down) / sigma)));
        for (int y = 0; y < 15; ++y) img.at<float>(y, x) = v;
    }
    cv::Mat blur, dx;
    cv::GaussianBlur(img, blur, cv::Size(0, 0), 1.0);
    cv::Sobel(blur, dx, CV_32F, 1, 0, 3);
    return dx.row(7).clone();
}

void testBlurredEdges()
{
    const double up = 60.4, down = 140.6;
    const cv::Mat roi = blurredEdgeRow(up, down);
    float mx = 0.f, mn = 0.f;
    const bool ok = refine(roi, mx, mn);
    const double eUp = std::fabs(mx - up), eDown = std::fabs(mn - down);
    check(ok && eUp < 0.1 && eDown < 0.1, "S03 blurred step edges within 0.1 px",
          "rising=" + std::to_string(mx) + " err=" + std::to_string(eUp) + ", falling=" + std::to_string(mn) +
              " err=" + std::to_string(eDown));
}

// S08: the same pipeline with the rising edge swept over 101 sub-pixel positions (60.00 ... 61.00).
void testBiasSweep()
{
    double worst = 0.0;
    bool allRefined = true;
    for (int k = 0; k <= 100; ++k) {
        const double up = 60.0 + k / 100.0;
        float mx = 0.f, mn = 0.f;
        if (!refine(blurredEdgeRow(up, 140.6), mx, mn)) { allRefined = false; continue; }
        worst = std::max(worst, std::fabs(mx - up));
    }
    check(allRefined && worst < 0.05, "S08 bias sweep over 101 edge positions: max error < 0.05 px",
          "max error=" + std::to_string(worst));
}

// S04 (characterization): with both neighbours equal to the extremum the 2023 lines compute 0/0.
// minMaxLoc never returns such a point (it returns the first maximum), so the call is made directly.
void testFlatNeighbourhood()
{
    cv::Mat roi(1, 10, CV_32F, cv::Scalar(5));
    roi.at<float>(8) = -5.f;  // a separate, well-defined minimum
    std::vector<cv::Point2f> pts;
    harness2026::subpixelBlock2023(roi, cv::Point(4, 0), 5.0, cv::Point(8, 0), -5.0, 0, pts);
    check(std::isnan(pts.at(0).x), "S04 characterization: flat neighbourhood gives NaN",
          "max x=" + std::to_string(pts.at(0).x));
}

// S05 (characterization): a near-flat peak whose float sum rounds the denominator to zero.
// A = 1 - 2^-24, v = 1, B = 1: in float, A + B rounds to 2, so the denominator is 0 and x is -inf.
void testFloatRoundingDenominator()
{
    cv::Mat roi(1, 12, CV_32F, cv::Scalar(0));
    roi.at<float>(3) = std::nextafter(1.0f, 0.0f);
    roi.at<float>(4) = 1.0f;
    roi.at<float>(5) = 1.0f;
    roi.at<float>(9) = -1.0f;
    float mx = 0.f, mn = 0.f;
    const bool ok = refine(roi, mx, mn);
    check(ok && !std::isfinite(mx), "S05 characterization: float rounding can zero the denominator",
          "max x=" + std::to_string(mx));
}

// S06: an extremum in the first column would make the 2023 lines read roi(-1). The harness guard
// detects this, and the block is not called (the 2023 lines have no guard).
void testEdgeGuard()
{
    cv::Mat roi(1, 10, CV_32F, cv::Scalar(0));
    roi.at<float>(0) = 9.f;
    roi.at<float>(5) = -9.f;
    float mx = 0.f, mn = 0.f;
    cv::Point maxloc;
    const bool refined = refine(roi, mx, mn, &maxloc);
    check(!refined && maxloc.x == 0, "S06 extremum at column 0 is caught before the 2023 lines run");
}

// S07: for extrema found by minMaxLoc the offset stays within 0.5 px (1000 random rows).
void testOffsetBound()
{
    std::uint32_t s = 12345u;
    auto rnd = [&s]() {
        s ^= s << 13;
        s ^= s >> 17;
        s ^= s << 5;
        return static_cast<float>(s % 2001u) / 10.f - 100.f;
    };
    int worst = 0;
    double maxOff = 0.0;
    for (int t = 0; t < 1000; ++t) {
        cv::Mat roi(1, 21, CV_32F);
        for (int x = 0; x < 21; ++x) roi.at<float>(x) = rnd();
        double minv = 0.0, maxv = 0.0;
        cv::Point minloc, maxloc;
        cv::minMaxLoc(roi, &minv, &maxv, &minloc, &maxloc);
        if (!harness2026::extremaAwayFromEdges(roi, maxloc, minloc)) continue;
        std::vector<cv::Point2f> pts;
        harness2026::subpixelBlock2023(roi, maxloc, maxv, minloc, minv, 0, pts);
        const double o1 = std::fabs(pts[0].x - maxloc.x), o2 = std::fabs(pts[1].x - minloc.x);
        maxOff = std::max(maxOff, std::max(o1, o2));
        if (o1 > 0.5 + 1e-6 || o2 > 0.5 + 1e-6) ++worst;
    }
    check(worst == 0, "S07 offsets from minMaxLoc extrema stay within 0.5 px",
          "max offset=" + std::to_string(maxOff));
}

}  // namespace

int main()
{
    testExactParabola();
    testSymmetric();
    testBlurredEdges();
    testFlatNeighbourhood();
    testFloatRoundingDenominator();
    testEdgeGuard();
    testOffsetBound();
    testBiasSweep();
    std::cout << (g_failures == 0 ? "ALL PASSED" : "FAILURES: " + std::to_string(g_failures)) << "\n";
    return g_failures == 0 ? 0 : 1;
}
