// ar_core.cpp - AR video player, 2026 reproduction (not the 2023 submission). See ar_core.hpp.
#include "ar_core.hpp"

#include <cmath>

#include <opencv2/calib3d.hpp>
#include <opencv2/imgproc.hpp>

namespace ar2026 {

const char* toString(FrameStatus s)
{
    switch (s) {
        case FrameStatus::Accepted: return "ACCEPTED";
        case FrameStatus::EmptyFrame: return "EMPTY_FRAME";
        case FrameStatus::NoReferenceDescriptors: return "NO_REFERENCE_DESCRIPTORS";
        case FrameStatus::NoFrameDescriptors: return "NO_FRAME_DESCRIPTORS";
        case FrameStatus::TooFewMatches: return "TOO_FEW_MATCHES";
        case FrameStatus::HomographyFailed: return "HOMOGRAPHY_FAILED";
        case FrameStatus::TooFewInliers: return "TOO_FEW_INLIERS";
        case FrameStatus::InvalidHomography: return "INVALID_HOMOGRAPHY";
    }
    return "UNKNOWN";
}

bool isUsableHomography(const cv::Mat& H)
{
    if (H.empty() || H.rows != 3 || H.cols != 3) return false;
    cv::Mat h;
    H.convertTo(h, CV_64F);
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 3; ++c)
            if (!std::isfinite(h.at<double>(r, c))) return false;
    return std::abs(cv::determinant(h)) > 1e-12;
}

Reference computeReference(const cv::Mat& refGray, const cv::Ptr<cv::Feature2D>& feature)
{
    Reference ref;
    if (refGray.empty() || feature.empty()) return ref;
    ref.size = refGray.size();
    feature->detectAndCompute(refGray, cv::noArray(), ref.keypoints, ref.descriptors);
    return ref;
}

std::vector<cv::DMatch> filterMatches(const std::vector<std::vector<cv::DMatch>>& knn, float ratio)
{
    std::vector<cv::DMatch> good;
    for (const auto& m : knn) {
        // 2026: knnMatch can return fewer than two neighbours; 2023 read m[1] unconditionally.
        if (m.size() < 2) continue;
        // 2026: same result as 2023 (0/0 is NaN and fails the test), written out explicitly.
        if (!(m[1].distance > 0.f)) continue;
        if (m[0].distance / m[1].distance < ratio) good.push_back(m[0]);
    }
    return good;
}

FrameStatus validateMatch(const std::vector<cv::Point2f>& refPoints,
                          const std::vector<cv::Point2f>& frmPoints,
                          const Params& p, cv::Mat& H, int& inliers)
{
    H.release();
    inliers = 0;
    if (refPoints.size() != frmPoints.size()) return FrameStatus::TooFewMatches;
    if (static_cast<int>(refPoints.size()) <= p.matchGate) return FrameStatus::TooFewMatches;

    cv::Mat mask;
    cv::Mat h;
    try {
        h = cv::findHomography(refPoints, frmPoints, cv::RANSAC, p.ransacReprojThreshold, mask);
    } catch (const cv::Exception&) {
        return FrameStatus::HomographyFailed;
    }
    if (h.empty() || mask.empty()) return FrameStatus::HomographyFailed;
    if (!isUsableHomography(h)) return FrameStatus::InvalidHomography;

    inliers = cv::countNonZero(mask);
    if (inliers <= p.inlierGate) return FrameStatus::TooFewInliers;

    H = h;
    return FrameStatus::Accepted;
}

MatchResult matchFrame(const Reference& ref, const cv::Mat& frame,
                       const cv::Ptr<cv::Feature2D>& feature,
                       const cv::Ptr<cv::DescriptorMatcher>& matcher, const Params& p)
{
    MatchResult r;
    if (frame.empty()) {
        r.status = FrameStatus::EmptyFrame;
        return r;
    }
    if (!ref.valid()) {
        r.status = FrameStatus::NoReferenceDescriptors;
        return r;
    }

    std::vector<cv::KeyPoint> frmKeypoints;
    cv::Mat frmDesc;
    feature->detectAndCompute(frame, cv::noArray(), frmKeypoints, frmDesc);
    r.frameKeypoints = static_cast<int>(frmKeypoints.size());
    if (frmDesc.empty()) {
        r.status = FrameStatus::NoFrameDescriptors;
        return r;
    }

    std::vector<std::vector<cv::DMatch>> knn;
    matcher->knnMatch(ref.descriptors, frmDesc, knn, 2);
    const std::vector<cv::DMatch> good = filterMatches(knn, p.ratio);
    r.goodMatches = static_cast<int>(good.size());

    std::vector<cv::Point2f> pts1, pts2;
    for (const auto& m : good) {
        pts1.push_back(ref.keypoints[m.queryIdx].pt);
        pts2.push_back(frmKeypoints[m.trainIdx].pt);
    }

    cv::Mat H1;
    int inliers = 0;
    r.status = validateMatch(pts1, pts2, p, H1, inliers);
    r.inliers = inliers;
    if (r.status != FrameStatus::Accepted) return r;

    const float w = static_cast<float>(ref.size.width);
    const float h = static_cast<float>(ref.size.height);
    std::vector<cv::Point2f> cornersFrom = {
        cv::Point2f(0.f, 0.f), cv::Point2f(w - 1.f, 0.f), cv::Point2f(w - 1.f, h - 1.f), cv::Point2f(0.f, h - 1.f)};
    std::vector<cv::Point2f> corners;
    cv::perspectiveTransform(cornersFrom, corners, H1);
    for (const auto& c : corners) {
        if (!std::isfinite(c.x) || !std::isfinite(c.y)) {
            r.status = FrameStatus::InvalidHomography;
            return r;
        }
    }
    r.H = H1;
    r.corners = corners;
    return r;
}

bool calcHomography(const cv::Size& overlaySize, const std::vector<cv::Point2f>& corners, cv::Mat& H2)
{
    H2.release();
    if (overlaySize.width < 2 || overlaySize.height < 2 || corners.size() != 4) return false;
    const float w = static_cast<float>(overlaySize.width);
    const float h = static_cast<float>(overlaySize.height);
    std::vector<cv::Point2f> cornersFrom = {
        cv::Point2f(0.f, 0.f), cv::Point2f(w - 1.f, 0.f), cv::Point2f(w - 1.f, h - 1.f), cv::Point2f(0.f, h - 1.f)};
    cv::Mat t;
    try {
        t = cv::getPerspectiveTransform(cornersFrom, corners);
    } catch (const cv::Exception&) {
        return false;
    }
    if (!isUsableHomography(t)) return false;
    H2 = t;
    return true;
}

void generateMask(const cv::Size& overlaySize, const cv::Size& frameSize, const cv::Mat& H2, cv::Mat& mask)
{
    // As in 2023: a white image of the overlay size, warped with the overlay's transform.
    cv::Mat white(overlaySize, CV_8UC3, cv::Scalar(255, 255, 255));
    mask = cv::Mat::zeros(frameSize, white.type());
    cv::warpPerspective(white, mask, H2, frameSize);
}

bool compositeOverlay(cv::Mat& frame, const cv::Mat& overlay, const std::vector<cv::Point2f>& corners)
{
    if (frame.empty() || overlay.empty() || frame.type() != CV_8UC3) return false;
    cv::Mat src = overlay;
    if (overlay.type() == CV_8UC1) cv::cvtColor(overlay, src, cv::COLOR_GRAY2BGR);
    if (src.type() != CV_8UC3) return false;

    cv::Mat H2;
    if (!calcHomography(src.size(), corners, H2)) return false;

    cv::Mat dst;
    cv::warpPerspective(src, dst, H2, frame.size());
    cv::Mat mask;
    generateMask(src.size(), frame.size(), H2, mask);
    dst.copyTo(frame, mask);
    return true;
}

}  // namespace ar2026
