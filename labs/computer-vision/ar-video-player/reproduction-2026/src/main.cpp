// main.cpp - AR video player, 2026 reproduction (not the 2023 submission).
// Paths and the input source come from the command line instead of being hard-coded. A camera is
// opened only when --camera is given. See ../README.md and ../CHANGES.md.
// Written in 2026 with an AI coding assistant. Built and tested on 2026-12-02 (see ../README.md).
#include <cctype>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

#include <opencv2/highgui.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/videoio.hpp>

#include "ar_core.hpp"

namespace {

void printUsage()
{
    std::cerr
        << "usage: ar_video_player_2026 --reference <image> --overlay <video|image>\n"
        << "                            (--camera <index> | --input <video|image-sequence>)\n"
        << "                            [--output-dir <dir>] [--report <csv>] [--no-display]\n"
        << "                            [--max-frames <n>]\n"
        << "  --input accepts anything cv::VideoCapture opens, e.g. frames/frame_%03d.png\n"
        << "  --output-dir must exist; composited frames are written as frame_00000.png, ...\n";
}

bool isStillImage(const std::string& path)
{
    if (path.find('%') != std::string::npos) return false;  // image-sequence pattern
    const std::string exts[] = {".png", ".jpg", ".jpeg", ".bmp", ".tif", ".tiff"};
    std::string lower = path;
    for (auto& ch : lower) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    for (const auto& e : exts)
        if (lower.size() >= e.size() && lower.compare(lower.size() - e.size(), e.size(), e) == 0) return true;
    return false;
}

struct Options {
    std::string reference, overlay, input, outputDir, report;
    int camera = -1;
    bool display = true;
    long maxFrames = -1;
};

// Returns 0 on success, 2 on a usage error.
int parseArgs(int argc, char** argv, Options& o)
{
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        auto next = [&](std::string& dst) -> bool {
            if (i + 1 >= argc) return false;
            dst = argv[++i];
            return true;
        };
        std::string v;
        if (a == "--reference") { if (!next(o.reference)) return 2; }
        else if (a == "--overlay") { if (!next(o.overlay)) return 2; }
        else if (a == "--input") { if (!next(o.input)) return 2; }
        else if (a == "--output-dir") { if (!next(o.outputDir)) return 2; }
        else if (a == "--report") { if (!next(o.report)) return 2; }
        else if (a == "--no-display") { o.display = false; }
        else if (a == "--camera" || a == "--max-frames") {
            if (!next(v)) return 2;
            try {
                const long n = std::stol(v);
                if (n < 0) return 2;
                if (a == "--camera") o.camera = static_cast<int>(n); else o.maxFrames = n;
            } catch (const std::exception&) {
                return 2;
            }
        }
        else if (a == "--help" || a == "-h") { return 2; }
        else { std::cerr << "unknown argument: " << a << "\n"; return 2; }
    }
    if (o.reference.empty() || o.overlay.empty()) return 2;
    if ((o.camera >= 0) == !o.input.empty()) return 2;  // exactly one input source
    return 0;
}

}  // namespace

int main(int argc, char** argv)
{
    Options opt;
    if (parseArgs(argc, argv, opt) != 0) {
        printUsage();
        return 2;
    }

    // Reference image (read as grayscale, as in 2023).
    cv::Mat ref = cv::imread(opt.reference, cv::IMREAD_GRAYSCALE);
    if (ref.empty()) {
        std::cerr << "cannot read reference image: " << opt.reference << "\n";
        return 1;
    }
    cv::Ptr<cv::Feature2D> feature = cv::SIFT::create();
    const ar2026::Reference reference = ar2026::computeReference(ref, feature);
    if (!reference.valid()) {
        std::cerr << "reference image has no SIFT descriptors; nothing can be matched\n";
        return 3;
    }
    cv::Ptr<cv::DescriptorMatcher> matcher = cv::BFMatcher::create();  // NORM_L2, as in 2023
    const ar2026::Params params;

    // Overlay: a video (stops when it ends, as in 2023) or a still image.
    cv::Mat stillOverlay;
    cv::VideoCapture overlayCap;
    if (isStillImage(opt.overlay)) {
        stillOverlay = cv::imread(opt.overlay, cv::IMREAD_COLOR);
        if (stillOverlay.empty()) {
            std::cerr << "cannot read overlay image: " << opt.overlay << "\n";
            return 1;
        }
    } else if (!overlayCap.open(opt.overlay)) {
        std::cerr << "cannot open overlay video: " << opt.overlay << "\n";
        return 1;
    }

    // Input: camera only when asked for, otherwise a video file or an image sequence.
    cv::VideoCapture input;
    const bool opened = opt.camera >= 0 ? input.open(opt.camera) : input.open(opt.input);
    if (!opened) {
        std::cerr << "cannot open input source\n";
        return 1;
    }

    std::ofstream report;
    if (!opt.report.empty()) {
        report.open(opt.report);
        if (!report) {
            std::cerr << "cannot write report: " << opt.report << "\n";
            return 1;
        }
        report << "frame,status,frame_keypoints,good_matches,inliers,composited\n";
    }

    long frameIdx = 0;
    cv::Mat frame, overlay;
    while (opt.maxFrames < 0 || frameIdx < opt.maxFrames) {
        input >> frame;
        if (frame.empty()) break;  // end of input (2023: "Camera input has failed")
        if (stillOverlay.empty()) {
            overlayCap >> overlay;
            if (overlay.empty()) break;  // end of overlay video (2023 behaviour, no looping)
        } else {
            overlay = stillOverlay;
        }

        const ar2026::MatchResult m = ar2026::matchFrame(reference, frame, feature, matcher, params);
        bool composited = false;
        if (m.status == ar2026::FrameStatus::Accepted) {
            composited = ar2026::compositeOverlay(frame, overlay, m.corners);
            std::cout << "frame " << frameIdx << ": inliers " << m.inliers
                      << (composited ? "" : " (overlay not placed)") << "\n";
        }
        if (report.is_open()) {
            report << frameIdx << ',' << ar2026::toString(m.status) << ',' << m.frameKeypoints << ','
                   << m.goodMatches << ',' << m.inliers << ',' << (composited ? 1 : 0) << '\n';
        }
        if (!opt.outputDir.empty()) {
            char name[32];
            std::snprintf(name, sizeof(name), "/frame_%05ld.png", frameIdx);
            if (!cv::imwrite(opt.outputDir + name, frame)) {
                std::cerr << "cannot write to output directory: " << opt.outputDir << "\n";
                return 1;
            }
        }
        if (opt.display) {
            cv::imshow("frame", frame);
            if (cv::waitKey(20) == 27) break;  // Esc, as in 2023
        }
        ++frameIdx;
    }

    if (opt.display) cv::destroyAllWindows();
    return 0;
}
