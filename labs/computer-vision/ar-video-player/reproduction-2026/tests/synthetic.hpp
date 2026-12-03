// synthetic.hpp - program-generated test images for the 2026 AR reproduction (no external assets).
// The generator is a fixed xorshift32 sequence, so python_reference/check_ar_pipeline.py draws the
// same shapes in the same order. Every random draw is a separate statement because C++ does not fix
// the evaluation order of function arguments.
#ifndef AR2026_SYNTHETIC_HPP_
#define AR2026_SYNTHETIC_HPP_

#include <cstdint>
#include <vector>

#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>

namespace synthetic {

struct XorShift32 {
    std::uint32_t s;
    explicit XorShift32(std::uint32_t seed) : s(seed ? seed : 1u) {}
    std::uint32_t next()
    {
        s ^= s << 13;
        s ^= s >> 17;
        s ^= s << 5;
        return s;
    }
    // integer in [lo, hi)
    int range(int lo, int hi) { return lo + static_cast<int>(next() % static_cast<std::uint32_t>(hi - lo)); }
};

// Grayscale texture of filled circles, filled rectangles and lines: many distinctive SIFT features.
inline cv::Mat makeTexture(cv::Size size, std::uint32_t seed, int shapes = 150)
{
    XorShift32 rng(seed);
    const int bg = rng.range(60, 200);
    cv::Mat img(size, CV_8UC1, cv::Scalar(bg));
    for (int i = 0; i < shapes; ++i) {
        const int kind = rng.range(0, 3);
        const int gray = rng.range(0, 256);
        const int ax = rng.range(0, size.width);
        const int ay = rng.range(0, size.height);
        if (kind == 0) {
            const int radius = rng.range(4, 40);
            cv::circle(img, cv::Point(ax, ay), radius, cv::Scalar(gray), -1);
        } else if (kind == 1) {
            const int dx = rng.range(-60, 61);
            const int dy = rng.range(-60, 61);
            cv::rectangle(img, cv::Point(ax, ay), cv::Point(ax + dx, ay + dy), cv::Scalar(gray), -1);
        } else {
            const int bx = rng.range(0, size.width);
            const int by = rng.range(0, size.height);
            const int thickness = rng.range(1, 5);
            cv::line(img, cv::Point(ax, ay), cv::Point(bx, by), cv::Scalar(gray), thickness);
        }
    }
    return img;
}

inline std::vector<cv::Point2f> rectCorners(cv::Size s)
{
    const float w = static_cast<float>(s.width);
    const float h = static_cast<float>(s.height);
    return {cv::Point2f(0.f, 0.f), cv::Point2f(w - 1.f, 0.f), cv::Point2f(w - 1.f, h - 1.f), cv::Point2f(0.f, h - 1.f)};
}

// Places `ref` (grayscale) into a flat BGR frame with a known perspective transform.
inline cv::Mat placeWithPerspective(const cv::Mat& ref, cv::Size frameSize, const std::vector<cv::Point2f>& quad,
                                    int background, cv::Mat* Htrue = nullptr)
{
    const cv::Mat H = cv::getPerspectiveTransform(rectCorners(ref.size()), quad);
    cv::Mat gray(frameSize, CV_8UC1, cv::Scalar(background));
    cv::warpPerspective(ref, gray, H, frameSize, cv::INTER_LINEAR, cv::BORDER_TRANSPARENT);
    cv::Mat bgr;
    cv::cvtColor(gray, bgr, cv::COLOR_GRAY2BGR);
    if (Htrue) *Htrue = H;
    return bgr;
}

}  // namespace synthetic

#endif  // AR2026_SYNTHETIC_HPP_
