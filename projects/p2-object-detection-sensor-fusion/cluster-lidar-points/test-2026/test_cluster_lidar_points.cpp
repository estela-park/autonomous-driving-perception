// test_cluster_lidar_points.cpp - 2026 tests for the unchanged 2023 ClusterLidarPoints module.
//
// AI-assisted 2026 verification work (written 2026-12-02 with an AI coding assistant).
// The 2023 module in ../include and ../src is compiled as it is; nothing in it is changed.
// Only the public interface is used: the YAML constructor and getCenters().
// All points are synthetic and generated here; no LiDAR recording is used.
// "Characterization" checks record what the 2023 code does. They are not claims that this
// behaviour is the best possible one.
//
// Usage: test_cluster_lidar_points <TEST_ID | all> [output_dir]
//   output_dir is used by VIZ (image and CSV) and by "all" (results CSV).
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include <opencv2/core.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>
#include <yaml-cpp/yaml.h>

#include "ObjectDetectionSystem/ClusterLidarPoints.hpp"
#include "synthetic_scenes.hpp"

namespace {

using namespace clp2026;

template <typename PREC>
Pts centersOf(const Pts& pts, double eps = kEps, int minPts = kMinPts)
{
    Xycar::ClusterLidarPoints<PREC> clusterer(makeConfig(eps, minPts));
    return clusterer.getCenters(pts);
}

struct Result {
    bool pass;
    std::string detail;
};

// ---------------------------------------------------------------------------------------------

Result D01_empty()
{
    const Pts c = centersOf<float>({});
    return {c.empty(), "centres=" + str(c)};
}

Result D02_single_point()
{
    const Pts c = centersOf<float>({{50, 50}});
    return {c.empty(), "centres=" + str(c) + " (a single point is noise)"};
}

Result D03_below_min_points()
{
    const Pts three = {{10, 10}, {11, 10}, {10, 11}};
    const Pts c = centersOf<float>(three);
    return {c.empty(), "3 mutual neighbours with minimum_points 4 -> centres=" + str(c)};
}

Result D04_exactly_min_points()
{
    const Pts four = {{10, 10}, {12, 10}, {10, 12}, {12, 12}};
    const Pts c = centersOf<float>(four);
    return {c == Pts{{11, 11}}, "4 points (self counted) -> centres=" + str(c) + ", expected [(11,11)]"};
}

Result D05_epsilon_boundary()
{
    // minimum_points 2 isolates the pairwise neighbour test: a pair forms a cluster only if the two
    // points are neighbours, i.e. their distance is strictly below epsilon.
    const Pts at = centersOf<float>({{0, 0}, {20, 0}}, kEps, 2);
    const Pts diag = centersOf<float>({{0, 0}, {12, 16}}, kEps, 2);
    const Pts below = centersOf<float>({{0, 0}, {19, 0}}, kEps, 2);
    const Pts atD = centersOf<double>({{0, 0}, {20, 0}}, kEps, 2);
    const Pts belowD = centersOf<double>({{0, 0}, {19, 0}}, kEps, 2);
    const bool ok = at.empty() && diag.empty() && below == Pts{{9, 0}} && atD.empty() && belowD == Pts{{9, 0}};
    return {ok, "d=20: " + str(at) + ", d=20 (12,16): " + str(diag) + ", d=19: " + str(below) +
                    " | double: d=20 " + str(atD) + ", d=19 " + str(belowD) + " (expected: no cluster at d = eps)"};
}

Result D06_three_clusters_with_noise()
{
    const ThreeClusters s = threeClusters();
    const Pts c = centersOf<float>(s.all);
    return {c.size() == 3 && sameSet(c, s.expected),
            "points=" + std::to_string(s.all.size()) + " (noise " + std::to_string(s.noise.size()) +
                ") centres=" + str(sorted(c)) + " expected=" + str(sorted(s.expected))};
}

Result D07_border_point_order()
{
    // Characterization: a border point joins the cluster that reaches it first (input order).
    const Pts aFirst = centersOf<float>(concat({kRowA, kRowB, {kBridge}}));
    const Pts bFirst = centersOf<float>(concat({kRowB, kRowA, {kBridge}}));
    const Pts expA = {truncatedMean(concat({kRowA, {kBridge}})), truncatedMean(kRowB)};  // (95,100) (149,100)
    const Pts expB = {truncatedMean(kRowA), truncatedMean(concat({kRowB, {kBridge}}))};  // (91,100) (144,100)
    const bool ok = sameSet(aFirst, expA) && sameSet(bFirst, expB);
    return {ok, "A first: " + str(sorted(aFirst)) + " expected " + str(sorted(expA)) + "; B first: " +
                    str(sorted(bFirst)) + " expected " + str(sorted(expB)) +
                    " (2 clusters in both cases; the bridge point is not a core point)"};
}

Result D08_noise_relabelled_as_border()
{
    // The bridge point comes first, has 2 neighbours (itself and A[0]) < 4 and is marked noise.
    // When row A is expanded it is reached again and must become a border point of A.
    const Pts c = centersOf<float>(concat({{kBridge}, kRowA}));
    const Pts withP = {truncatedMean(concat({kRowA, {kBridge}}))};  // (95,100)
    const Pts withoutP = {truncatedMean(kRowA)};                    // (91,100)
    return {c == withP, "centres=" + str(c) + " expected " + str(withP) + " (would be " + str(withoutP) +
                            " if the noise label were kept)"};
}

Result D09_duplicate_points()
{
    // Duplicates count separately, both for minimum_points and for the centre.
    const Pts fourSame(4, cv::Point(50, 60));
    const Pts threeSame(3, cv::Point(50, 60));
    const Pts weighted = {{10, 10}, {10, 10}, {10, 10}, {13, 10}};
    const Pts c4 = centersOf<float>(fourSame);
    const Pts c3 = centersOf<float>(threeSame);
    const Pts cw = centersOf<float>(weighted);
    const bool ok = c4 == Pts{{50, 60}} && c3.empty() && cw == Pts{{10, 10}};
    return {ok, "4 identical: " + str(c4) + "; 3 identical: " + str(c3) + "; 3x(10,10)+(13,10): " + str(cw) +
                    " (expected (10,10): 43/4 = 10.75 truncated; (11,10) if duplicates were merged)"};
}

Result D10_centre_truncation()
{
    // Characterization: the centre is sum/count with integer division, then + 0.5f, then cast to
    // int. The + 0.5f comes after the integer division, so it does not round: 1.5 -> 1, 0.5 -> 0.
    const Pts sq = {{1, 0}, {2, 0}, {1, 1}, {2, 1}};
    const Pts c = centersOf<float>(sq);
    return {c == Pts{{1, 0}}, "centres=" + str(c) + " (mean is (1.5, 0.5); rounding would give (2,1))"};
}

Result D11_input_order_invariance()
{
    const ThreeClusters s = threeClusters();
    const Pts ref = centersOf<float>(s.all);
    std::string detail;
    bool ok = ref.size() == 3;
    for (std::uint32_t seed : {1u, 2u, 3u, 4u, 5u}) {
        const Pts c = centersOf<float>(shuffled(s.all, seed));
        const bool same = sameSet(c, ref);
        ok = ok && same;
        detail += "seed " + std::to_string(seed) + (same ? " same; " : " DIFFERENT " + str(sorted(c)) + "; ");
    }
    return {ok, detail + "(no border point is shared between clusters in this scenario)"};
}

Result D12_two_thousand_points()
{
    XorShift32 rng(12u);
    Pts all;
    Pts expected;
    for (int gy = 0; gy < 5; ++gy) {
        for (int gx = 0; gx < 5; ++gx) {
            const Pts g = compactGroup({70 + gx * 100, 70 + gy * 100}, 80, 9, rng);
            expected.push_back(truncatedMean(g));
            all.insert(all.end(), g.begin(), g.end());
        }
    }
    all = shuffled(all, 7u);
    const auto t0 = std::chrono::steady_clock::now();
    const Pts c = centersOf<float>(all);
    const auto t1 = std::chrono::steady_clock::now();
    const double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
    std::ostringstream o;
    o << "N=" << all.size() << " clusters=" << c.size() << " elapsed_ms=" << ms
      << " (Debug build in Docker; timing is recorded, not a performance claim)";
    return {c.size() == 25 && sameSet(c, expected), o.str()};
}

Result D13_density_reachable_chain()
{
    // A line of points 6 px apart: the ends are 198 px apart, far beyond epsilon, but every point
    // is a core point (7 neighbours), so expansion must connect the whole line into one cluster.
    const Pts line = chainLine();
    const Pts c = centersOf<float>(line);
    const Pts expected = {truncatedMean(line)};
    return {c == expected, "34 points over 198 px -> centres=" + str(c) + " expected " + str(expected)};
}

Result D14_repeated_calls()
{
    const ThreeClusters s = threeClusters();
    const Pts four = {{10, 10}, {12, 10}, {10, 12}, {12, 12}};
    Xycar::ClusterLidarPoints<float> clusterer(makeConfig(kEps, kMinPts));
    const Pts r1 = clusterer.getCenters(s.all);
    const Pts r2 = clusterer.getCenters(four);
    const Pts r3 = clusterer.getCenters({});
    const Pts r4 = clusterer.getCenters(s.all);
    const Pts fresh = centersOf<float>(s.all);
    const bool ok = r1 == fresh && r4 == fresh && r2 == Pts{{11, 11}} && r3.empty();
    return {ok, "1st=" + str(sorted(r1)) + " 2nd=" + str(r2) + " 3rd(empty)=" + str(r3) + " 4th=" + str(sorted(r4)) +
                    " (4th must equal 1st and a fresh object)"};
}

Result D15_float_and_double()
{
    const ThreeClusters s = threeClusters();
    const Pts f = centersOf<float>(s.all);
    const Pts d = centersOf<double>(s.all);
    return {f == d && f.size() == 3, "float=" + str(sorted(f)) + " double=" + str(sorted(d))};
}

Result D16_noise_not_in_centre()
{
    const Pts four = {{10, 10}, {12, 10}, {10, 12}, {12, 12}};
    const Pts c = centersOf<float>(concat({four, {{200, 200}}, {{400, 50}}}));
    return {c == Pts{{11, 11}}, "cluster + 2 isolated points -> centres=" + str(c) + " expected [(11,11)]"};
}

// ---------------------------------------------------------------------------------------------
// VIZ: synthetic BEV scene (540 x 540 px, ego at the bottom centre as in the 2023 node), clustered
// by the 2023 code. The image is drawn from the C++ result.
Result VIZ_synthetic_bev(const std::string& outDir)
{
    const BevScene scene = bevScene();
    const std::vector<Pts>& objects = scene.objects;
    const Pts& all = scene.all;

    const Pts centres = centersOf<float>(all);

    cv::Mat img(540, 540, CV_8UC3, cv::Scalar(30, 30, 30));
    for (int r = 100; r <= 500; r += 100) cv::circle(img, {270, 540}, r, cv::Scalar(60, 60, 60), 1, cv::LINE_AA);
    cv::drawMarker(img, {270, 532}, cv::Scalar(255, 200, 0), cv::MARKER_TRIANGLE_UP, 14, 2);
    for (const auto& p : all) cv::circle(img, p, 2, cv::Scalar(220, 220, 220), -1, cv::LINE_AA);
    for (const auto& o : objects) cv::drawMarker(img, truncatedMean(o), cv::Scalar(80, 200, 80), cv::MARKER_CROSS, 12, 1);
    for (size_t i = 0; i < centres.size(); ++i) {
        cv::circle(img, centres[i], 7, cv::Scalar(60, 60, 255), 2, cv::LINE_AA);
        cv::putText(img, std::to_string(i + 1), centres[i] + cv::Point(9, -6), cv::FONT_HERSHEY_SIMPLEX, 0.45,
                    cv::Scalar(60, 60, 255), 1, cv::LINE_AA);
    }
    const std::vector<std::string> legend = {
        "2023 ClusterLidarPoints<float>::getCenters, run in C++ (2026 check)",
        "synthetic BEV points (white), eps 20 px, minimum_points 4",
        "red circle: centre returned by the 2023 code",
        "green cross: centre of the generated object (truncated mean)",
        "not a real LiDAR scan; not a driving result"};
    for (size_t i = 0; i < legend.size(); ++i)
        cv::putText(img, legend[i], {8, 18 + 16 * static_cast<int>(i)}, cv::FONT_HERSHEY_SIMPLEX, 0.4,
                    cv::Scalar(200, 200, 200), 1, cv::LINE_AA);

    const std::string png = outDir + "/dbscan_synthetic_bev_cpp.png";
    const bool wrote = cv::imwrite(png, img);
    std::ofstream csv(outDir + "/dbscan_synthetic_bev_cpp.csv");
    csv << "kind,index,x,y\n";
    for (size_t i = 0; i < all.size(); ++i) csv << "point," << i << "," << all[i].x << "," << all[i].y << "\n";
    for (size_t i = 0; i < centres.size(); ++i) csv << "cpp_centre," << i + 1 << "," << centres[i].x << "," << centres[i].y << "\n";
    for (size_t i = 0; i < objects.size(); ++i) {
        const cv::Point m = truncatedMean(objects[i]);
        csv << "generated_object_mean," << i + 1 << "," << m.x << "," << m.y << "\n";
    }
    Pts expected;
    for (const auto& o : objects) expected.push_back(truncatedMean(o));
    const bool ok = wrote && centres.size() == objects.size() && sameSet(centres, expected);
    return {ok, "points=" + std::to_string(all.size()) + " centres=" + str(sorted(centres)) + " generated=" +
                    str(sorted(expected)) + (wrote ? " image=" + png : " IMAGE NOT WRITTEN")};
}

}  // namespace

int main(int argc, char** argv)
{
    const std::string which = argc > 1 ? argv[1] : "all";
    const std::string outDir = argc > 2 ? argv[2] : ".";

    std::vector<std::pair<std::string, std::function<Result()>>> tests = {
        {"D01", D01_empty},
        {"D02", D02_single_point},
        {"D03", D03_below_min_points},
        {"D04", D04_exactly_min_points},
        {"D05", D05_epsilon_boundary},
        {"D06", D06_three_clusters_with_noise},
        {"D07", D07_border_point_order},
        {"D08", D08_noise_relabelled_as_border},
        {"D09", D09_duplicate_points},
        {"D10", D10_centre_truncation},
        {"D11", D11_input_order_invariance},
        {"D12", D12_two_thousand_points},
        {"D13", D13_density_reachable_chain},
        {"D14", D14_repeated_calls},
        {"D15", D15_float_and_double},
        {"D16", D16_noise_not_in_centre},
        {"VIZ", [&outDir]() { return VIZ_synthetic_bev(outDir); }}};

    int run = 0, failed = 0;
    std::ofstream csv;
    if (which == "all") {
        csv.open(outDir + "/dbscan_test_results.csv");
        csv << "test_id,result,detail\n";
    }
    for (const auto& t : tests) {
        if (which != "all" && which != t.first) continue;
        ++run;
        Result r{false, ""};
        try {
            r = t.second();
        } catch (const std::exception& e) {
            r = {false, std::string("exception: ") + e.what()};
        }
        if (!r.pass) ++failed;
        std::cout << (r.pass ? "PASS " : "FAIL ") << t.first << "  " << r.detail << "\n";
        if (csv.is_open()) {
            std::string d = r.detail;
            std::replace(d.begin(), d.end(), '"', '\'');
            csv << t.first << "," << (r.pass ? "PASS" : "FAIL") << ",\"" << d << "\"\n";
        }
    }
    if (run == 0) {
        std::cerr << "unknown test id: " << which << "\n";
        return 2;
    }
    std::cout << (failed == 0 ? "ALL PASSED" : "FAILURES: " + std::to_string(failed)) << " (" << run << " run)\n";
    return failed == 0 ? 0 : 1;
}
