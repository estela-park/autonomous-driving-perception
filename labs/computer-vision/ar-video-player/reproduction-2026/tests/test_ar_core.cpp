// test_ar_core.cpp - unit and synthetic tests for the 2026 AR reproduction.
// No GUI, no camera, no external files. Exit code 0 only if every check passes.
// Written in 2026 with an AI coding assistant. Built and run on 2026-12-02 (see ../README.md).
#include <algorithm>
#include <cmath>
#include <iostream>
#include <string>
#include <vector>

#include <opencv2/imgproc.hpp>

#include "../src/ar_core.hpp"
#include "synthetic.hpp"

namespace {

int g_failures = 0;

void check(bool ok, const std::string& name, const std::string& detail = "")
{
    std::cout << (ok ? "PASS " : "FAIL ") << name;
    if (!detail.empty()) std::cout << "  (" << detail << ")";
    std::cout << "\n";
    if (!ok) ++g_failures;
}

const cv::Size kRefSize(400, 300);
const cv::Size kFrameSize(960, 720);
const std::uint32_t kRefSeed = 2026u;
const std::uint32_t kOtherSeed = 7u;

std::vector<cv::Point2f> perspectiveQuad()
{
    return {cv::Point2f(180.f, 110.f), cv::Point2f(760.f, 160.f), cv::Point2f(700.f, 600.f), cv::Point2f(220.f, 560.f)};
}

double maxCornerError(const std::vector<cv::Point2f>& a, const std::vector<cv::Point2f>& b)
{
    double e = 0.0;
    for (size_t i = 0; i < a.size() && i < b.size(); ++i) e = std::max(e, static_cast<double>(cv::norm(a[i] - b[i])));
    return e;
}

cv::Mat quadMask(cv::Size size, const std::vector<cv::Point2f>& quad)
{
    std::vector<cv::Point> q;
    for (const auto& p : quad) q.emplace_back(cvRound(p.x), cvRound(p.y));
    cv::Mat m = cv::Mat::zeros(size, CV_8UC1);
    cv::fillConvexPoly(m, q, cv::Scalar(255));
    return m;
}

// T01: rows with 0 or 1 neighbours must not be read past their end.
void testFewerThanTwoNeighbours()
{
    std::vector<std::vector<cv::DMatch>> knn(4);
    knn[1] = {cv::DMatch(1, 0, 10.f)};
    knn[2] = {cv::DMatch(2, 0, 10.f), cv::DMatch(2, 1, 100.f)};  // ratio 0.1 -> kept
    knn[3] = {cv::DMatch(3, 0, 90.f), cv::DMatch(3, 1, 100.f)};  // ratio 0.9 -> rejected
    const auto good = ar2026::filterMatches(knn, 0.7f);
    check(good.size() == 1 && good[0].queryIdx == 2, "T01 ratio test skips rows with < 2 neighbours",
          "kept=" + std::to_string(good.size()));
}

// T02: a zero second distance is rejected (same result as the 2023 0/0 -> NaN comparison).
void testZeroSecondDistance()
{
    std::vector<std::vector<cv::DMatch>> knn = {{cv::DMatch(0, 0, 0.f), cv::DMatch(0, 1, 0.f)}};
    check(ar2026::filterMatches(knn, 0.7f).empty(), "T02 ratio test rejects 0/0");
}

// T03: a featureless reference is reported instead of matched against.
void testFlatReference()
{
    cv::Ptr<cv::Feature2D> sift = cv::SIFT::create();
    cv::Mat flat(kRefSize, CV_8UC1, cv::Scalar(128));
    const auto ref = ar2026::computeReference(flat, sift);
    check(!ref.valid(), "T03 flat reference has no descriptors", "keypoints=" + std::to_string(ref.keypoints.size()));
}

// T04, T05: empty frame and featureless frame.
void testEmptyAndFlatFrames(const ar2026::Reference& ref, const cv::Ptr<cv::Feature2D>& sift,
                            const cv::Ptr<cv::DescriptorMatcher>& bf)
{
    const ar2026::Params p;
    const auto r1 = ar2026::matchFrame(ref, cv::Mat(), sift, bf, p);
    check(r1.status == ar2026::FrameStatus::EmptyFrame, "T04 empty frame", ar2026::toString(r1.status));
    cv::Mat flat(kFrameSize, CV_8UC3, cv::Scalar(128, 128, 128));
    const auto r2 = ar2026::matchFrame(ref, flat, sift, bf, p);
    check(r2.status == ar2026::FrameStatus::NoFrameDescriptors, "T05 featureless frame", ar2026::toString(r2.status));
}

// T06: known perspective placement is found, corners within 2 px.
void testKnownPerspective(const cv::Mat& refImg, const ar2026::Reference& ref, const cv::Ptr<cv::Feature2D>& sift,
                          const cv::Ptr<cv::DescriptorMatcher>& bf)
{
    const auto quad = perspectiveQuad();
    const cv::Mat frame = synthetic::placeWithPerspective(refImg, kFrameSize, quad, 90);
    const auto r = ar2026::matchFrame(ref, frame, sift, bf, ar2026::Params());
    const bool ok = r.status == ar2026::FrameStatus::Accepted && maxCornerError(r.corners, quad) <= 2.0;
    check(ok, "T06 known perspective accepted, corner error <= 2 px",
          std::string(ar2026::toString(r.status)) + " inliers=" + std::to_string(r.inliers) +
              (r.corners.empty() ? "" : " err=" + std::to_string(maxCornerError(r.corners, quad))));
}

// T07: a textured frame without the target is not accepted.
void testNoTarget(const ar2026::Reference& ref, const cv::Ptr<cv::Feature2D>& sift,
                  const cv::Ptr<cv::DescriptorMatcher>& bf)
{
    cv::Mat other;
    cv::cvtColor(synthetic::makeTexture(kFrameSize, kOtherSeed), other, cv::COLOR_GRAY2BGR);
    const auto r = ar2026::matchFrame(ref, other, sift, bf, ar2026::Params());
    check(r.status != ar2026::FrameStatus::Accepted, "T07 frame without the target is rejected",
          std::string(ar2026::toString(r.status)) + " good=" + std::to_string(r.goodMatches) +
              " inliers=" + std::to_string(r.inliers));
}

// T08-T10: gate and homography failure paths.
void testHomographyFailures()
{
    const ar2026::Params p;
    cv::Mat H;
    int inl = 0;
    std::vector<cv::Point2f> four = {{0, 0}, {10, 0}, {10, 10}, {0, 10}};
    check(ar2026::validateMatch(four, four, p, H, inl) == ar2026::FrameStatus::TooFewMatches && H.empty(),
          "T08 four point pairs fail the > 4 gate");

    std::vector<cv::Point2f> same(10, cv::Point2f(50.f, 50.f));
    const auto s1 = ar2026::validateMatch(same, same, p, H, inl);
    check(s1 != ar2026::FrameStatus::Accepted && H.empty(), "T09 identical points are not accepted",
          ar2026::toString(s1));

    std::vector<cv::Point2f> line;
    for (int i = 0; i < 80; ++i) line.emplace_back(5.f * i, 2.f * i);
    const auto s2 = ar2026::validateMatch(line, line, p, H, inl);
    check(s2 != ar2026::FrameStatus::Accepted && H.empty(), "T10 collinear points are not accepted",
          ar2026::toString(s2));

    cv::Mat H2;
    std::vector<cv::Point2f> collapsed(4, cv::Point2f(0.f, 0.f));
    check(!ar2026::calcHomography(cv::Size(320, 240), collapsed, H2), "T11 collapsed quadrilateral is rejected");
}

// T12: the compositing mask and the warped overlay cover the same quadrilateral.
void testMaskAlignment()
{
    const std::vector<cv::Point2f> quad = {{120.f, 80.f}, {500.f, 120.f}, {470.f, 400.f}, {150.f, 380.f}};
    const cv::Size frameSize(640, 480);
    const cv::Size overlaySize(320, 240);
    cv::Mat H2;
    const bool okH = ar2026::calcHomography(overlaySize, quad, H2);
    cv::Mat mask;
    if (okH) ar2026::generateMask(overlaySize, frameSize, H2, mask);

    cv::Mat frame(frameSize, CV_8UC3, cv::Scalar(50, 50, 50));
    const cv::Mat overlay(overlaySize, CV_8UC3, cv::Scalar(0, 0, 255));
    const bool okC = ar2026::compositeOverlay(frame, overlay, quad);

    const cv::Mat expected = quadMask(frameSize, quad);
    double iou = 0.0;
    int insideWrong = -1, outsideWrong = -1;
    if (okH && okC) {
        cv::Mat m1;
        cv::extractChannel(mask, m1, 0);
        cv::Mat inter, uni;
        cv::bitwise_and(m1 > 0, expected > 0, inter);
        cv::bitwise_or(m1 > 0, expected > 0, uni);
        iou = static_cast<double>(cv::countNonZero(inter)) / std::max(1, cv::countNonZero(uni));

        cv::Mat inner, outer;
        cv::erode(expected, inner, cv::Mat(), cv::Point(-1, -1), 2);
        cv::dilate(expected, outer, cv::Mat(), cv::Point(-1, -1), 2);
        cv::Mat isRed, isBg;
        cv::inRange(frame, cv::Scalar(0, 0, 250), cv::Scalar(5, 5, 255), isRed);
        cv::inRange(frame, cv::Scalar(50, 50, 50), cv::Scalar(50, 50, 50), isBg);
        insideWrong = cv::countNonZero(inner & ~isRed);
        outsideWrong = cv::countNonZero(~outer & ~isBg);
    }
    check(okH && okC && iou >= 0.98 && insideWrong == 0 && outsideWrong == 0,
          "T12 mask and overlay are aligned with the target quadrilateral",
          "IoU=" + std::to_string(iou) + " inside_wrong=" + std::to_string(insideWrong) +
              " outside_wrong=" + std::to_string(outsideWrong));
}

// T13: end to end on a synthetic frame: match, composite, overlay covers the target.
void testEndToEnd(const cv::Mat& refImg, const ar2026::Reference& ref, const cv::Ptr<cv::Feature2D>& sift,
                  const cv::Ptr<cv::DescriptorMatcher>& bf)
{
    const auto quad = perspectiveQuad();
    cv::Mat frame = synthetic::placeWithPerspective(refImg, kFrameSize, quad, 90);
    const auto r = ar2026::matchFrame(ref, frame, sift, bf, ar2026::Params());
    bool placed = false;
    double cover = 0.0;
    if (r.status == ar2026::FrameStatus::Accepted) {
        const cv::Mat overlay(cv::Size(320, 180), CV_8UC3, cv::Scalar(0, 200, 0));
        placed = ar2026::compositeOverlay(frame, overlay, r.corners);
        cv::Mat inner, isGreen;
        cv::erode(quadMask(kFrameSize, quad), inner, cv::Mat(), cv::Point(-1, -1), 3);
        cv::inRange(frame, cv::Scalar(0, 195, 0), cv::Scalar(5, 205, 5), isGreen);
        cover = static_cast<double>(cv::countNonZero(inner & isGreen)) / std::max(1, cv::countNonZero(inner));
    }
    check(placed && cover >= 0.95, "T13 end to end: overlay covers >= 95 % of the target",
          "cover=" + std::to_string(cover));
}

}  // namespace

int main()
{
    cv::Ptr<cv::Feature2D> sift = cv::SIFT::create();
    cv::Ptr<cv::DescriptorMatcher> bf = cv::BFMatcher::create();
    const cv::Mat refImg = synthetic::makeTexture(kRefSize, kRefSeed);
    const ar2026::Reference ref = ar2026::computeReference(refImg, sift);
    check(ref.valid(), "T00 synthetic reference has descriptors", "keypoints=" + std::to_string(ref.keypoints.size()));

    testFewerThanTwoNeighbours();
    testZeroSecondDistance();
    testFlatReference();
    testEmptyAndFlatFrames(ref, sift, bf);
    testKnownPerspective(refImg, ref, sift, bf);
    testNoTarget(ref, sift, bf);
    testHomographyFailures();
    testMaskAlignment();
    testEndToEnd(refImg, ref, sift, bf);

    std::cout << (g_failures == 0 ? "ALL PASSED" : "FAILURES: " + std::to_string(g_failures)) << "\n";
    return g_failures == 0 ? 0 : 1;
}
