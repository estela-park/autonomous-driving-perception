// ar_core.hpp - AR video player, 2026 reproduction (not the 2023 submission).
//
// Same processing structure as ../../src/ar_video_player.cpp (2023): SIFT, BFMatcher k-NN, ratio test,
// RANSAC homography with an inlier gate, a second 4-point homography and mask-based compositing.
// Changes are limited to input handling and failure checks; see ../CHANGES.md.
// Written in 2026 with an AI coding assistant. Built and tested on 2026-12-02 (see ../README.md).
#ifndef AR2026_AR_CORE_HPP_
#define AR2026_AR_CORE_HPP_

#include <vector>

#include <opencv2/core.hpp>
#include <opencv2/features2d.hpp>

namespace ar2026 {

// Thresholds kept from 2023. Both gates accept a count only if it is strictly greater than the value,
// as in the 2023 code (refPoints.size() > 4, num_inliers > 50).
struct Params {
    float ratio = 0.7f;                  // Lowe ratio test
    double ransacReprojThreshold = 3.0;  // px, findHomography(RANSAC)
    int matchGate = 4;                   // accept if good matches > matchGate
    int inlierGate = 50;                 // accept if RANSAC inliers > inlierGate (2023 comment: 15 for ORB)
};

enum class FrameStatus {
    Accepted,
    EmptyFrame,
    NoReferenceDescriptors,
    NoFrameDescriptors,
    TooFewMatches,
    HomographyFailed,
    TooFewInliers,
    InvalidHomography
};

const char* toString(FrameStatus s);

// compute_ref() in 2023.
struct Reference {
    cv::Size size;
    std::vector<cv::KeyPoint> keypoints;
    cv::Mat descriptors;
    bool valid() const { return size.width > 1 && size.height > 1 && !descriptors.empty(); }
};

Reference computeReference(const cv::Mat& refGray, const cv::Ptr<cv::Feature2D>& feature);

// Ratio test from match_desc() in 2023. Rows with fewer than two neighbours are skipped (2026 check).
std::vector<cv::DMatch> filterMatches(const std::vector<std::vector<cv::DMatch>>& knn, float ratio);

// validateMatch() in 2023: point-count gate, RANSAC homography, inlier gate.
FrameStatus validateMatch(const std::vector<cv::Point2f>& refPoints,
                          const std::vector<cv::Point2f>& frmPoints,
                          const Params& p, cv::Mat& H, int& inliers);

struct MatchResult {
    FrameStatus status = FrameStatus::EmptyFrame;
    int frameKeypoints = 0;
    int goodMatches = 0;
    int inliers = 0;
    cv::Mat H;                         // reference -> frame, set only when accepted
    std::vector<cv::Point2f> corners;  // reference corners in the frame, set only when accepted
};

// match_desc() in 2023.
MatchResult matchFrame(const Reference& ref, const cv::Mat& frame,
                       const cv::Ptr<cv::Feature2D>& feature,
                       const cv::Ptr<cv::DescriptorMatcher>& matcher, const Params& p);

// calcHomography() in 2023: overlay corners -> projected quadrilateral (4-point transform).
bool calcHomography(const cv::Size& overlaySize, const std::vector<cv::Point2f>& corners, cv::Mat& H2);

// generateMask() in 2023: a white canvas warped with the same H2 as the overlay.
void generateMask(const cv::Size& overlaySize, const cv::Size& frameSize, const cv::Mat& H2, cv::Mat& mask);

// The compositing step of main() in 2023. Returns false (frame unchanged) if the overlay cannot be placed.
bool compositeOverlay(cv::Mat& frame, const cv::Mat& overlay, const std::vector<cv::Point2f>& corners);

// 2026 helper: 3x3, all entries finite, not rank-deficient.
bool isUsableHomography(const cv::Mat& H);

}  // namespace ar2026

#endif  // AR2026_AR_CORE_HPP_
