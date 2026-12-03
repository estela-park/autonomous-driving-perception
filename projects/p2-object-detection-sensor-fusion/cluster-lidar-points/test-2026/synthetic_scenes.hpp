// synthetic_scenes.hpp - synthetic point sets for the 2026 ClusterLidarPoints tests.
//
// AI-assisted 2026 verification work (written 2026-12-02 with an AI coding assistant).
// Shared by test_cluster_lidar_points.cpp and by the visual-data export tool, so both use exactly
// the same points. Every point is generated here from fixed xorshift32 seeds; no LiDAR recording
// is used.
#ifndef CLP2026_SYNTHETIC_SCENES_HPP_
#define CLP2026_SYNTHETIC_SCENES_HPP_

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <sstream>
#include <string>
#include <vector>

#include <opencv2/core.hpp>
#include <yaml-cpp/yaml.h>

namespace clp2026 {

using Pts = std::vector<cv::Point>;

// Values in the 2023 P2 configuration (epsilon in BEV pixels, minimum_points includes the point itself).
inline constexpr double kEps = 20.0;
inline constexpr int kMinPts = 4;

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
    int range(int lo, int hi) { return lo + static_cast<int>(next() % static_cast<std::uint32_t>(hi - lo)); }
};

inline YAML::Node makeConfig(double eps, int minPts)
{
    std::ostringstream y;
    y << "DBSCAN:\n  epsilon: " << eps << "\n  minimum_points: " << minPts << "\n";
    return YAML::Load(y.str());
}

inline Pts sorted(Pts v)
{
    std::sort(v.begin(), v.end(), [](const cv::Point& a, const cv::Point& b) {
        return a.x < b.x || (a.x == b.x && a.y < b.y);
    });
    return v;
}

inline bool sameSet(const Pts& a, const Pts& b) { return sorted(a) == sorted(b); }

inline std::string str(const Pts& v)
{
    std::ostringstream o;
    o << "[";
    for (size_t i = 0; i < v.size(); ++i) o << (i ? " " : "") << "(" << v[i].x << "," << v[i].y << ")";
    o << "]";
    return o.str();
}

// Mean with integer division, i.e. truncation for non-negative coordinates.
inline cv::Point truncatedMean(const Pts& v)
{
    int sx = 0, sy = 0;
    for (const auto& p : v) { sx += p.x; sy += p.y; }
    const int n = static_cast<int>(v.size());
    return {sx / n, sy / n};
}

inline Pts concat(std::initializer_list<Pts> parts)
{
    Pts out;
    for (const auto& p : parts) out.insert(out.end(), p.begin(), p.end());
    return out;
}

// Compact group: every point lies within `radius` of the centre, so with radius < eps / 2 all
// points are neighbours of each other.
inline Pts compactGroup(cv::Point c, int n, int radius, XorShift32& rng)
{
    Pts g;
    while (static_cast<int>(g.size()) < n) {
        const int dx = rng.range(-radius, radius + 1);
        const int dy = rng.range(-radius, radius + 1);
        if (dx * dx + dy * dy <= radius * radius) g.emplace_back(c.x + dx, c.y + dy);
    }
    return g;
}

inline double minDistance(const cv::Point& p, const Pts& set)
{
    double d = 1e9;
    for (const auto& q : set) d = std::min(d, cv::norm(p - q));
    return d;
}

// Isolated points: at least `gap` away from every point in `avoid` and from each other.
inline Pts isolatedPoints(int n, double gap, const Pts& avoid, XorShift32& rng, cv::Size area)
{
    Pts out;
    int attempts = 0;
    while (static_cast<int>(out.size()) < n && attempts < 100000) {
        ++attempts;
        cv::Point p(rng.range(0, area.width), rng.range(0, area.height));
        if (minDistance(p, avoid) >= gap && minDistance(p, out) >= gap) out.push_back(p);
    }
    return out;
}

inline Pts shuffled(Pts v, std::uint32_t seed)
{
    XorShift32 rng(seed);
    for (int i = static_cast<int>(v.size()) - 1; i > 0; --i) std::swap(v[i], v[rng.range(0, i + 1)]);
    return v;
}

// Scenario of D06, D11, D14, D15: three compact clusters and eight isolated noise points.
struct ThreeClusters {
    Pts a, b, c, noise, all;
    Pts expected;
};

inline ThreeClusters threeClusters()
{
    XorShift32 rng(2026u);
    ThreeClusters s;
    s.a = compactGroup({120, 150}, 25, 9, rng);
    s.b = compactGroup({300, 260}, 30, 9, rng);
    s.c = compactGroup({420, 420}, 20, 9, rng);
    const Pts clusters = concat({s.a, s.b, s.c});
    s.noise = isolatedPoints(8, 2.0 * kEps, clusters, rng, {540, 540});
    s.all = shuffled(concat({s.a, s.b, s.c, s.noise}), 99u);
    s.expected = {truncatedMean(s.a), truncatedMean(s.b), truncatedMean(s.c)};
    return s;
}

// D07/D08 layout: two dense rows A and B and one point P between them that is within eps of
// exactly one point of A and one point of B. P has 3 neighbours (itself included) < minPts,
// so P is a border point, never a core point.
inline const Pts kRowA = {{101, 100}, {96, 100}, {91, 100}, {86, 100}, {81, 100}};
inline const Pts kRowB = {{139, 100}, {144, 100}, {149, 100}, {154, 100}, {159, 100}};
inline const cv::Point kBridge(120, 100);

// D13: a line of points 6 px apart (34 points over 198 px).
inline Pts chainLine()
{
    Pts line;
    for (int i = 0; i < 34; ++i) line.emplace_back(100 + 6 * i, 300);
    return line;
}

inline Pts arc(cv::Point c, int radius, double fromDeg, double toDeg, int n, XorShift32& rng)
{
    Pts out;
    for (int i = 0; i < n; ++i) {
        const double t = (fromDeg + (toDeg - fromDeg) * i / (n - 1)) * CV_PI / 180.0;
        const int jx = rng.range(-1, 2);
        const int jy = rng.range(-1, 2);
        out.emplace_back(c.x + static_cast<int>(radius * std::cos(t)) + jx,
                         c.y + static_cast<int>(radius * std::sin(t)) + jy);
    }
    return out;
}

inline Pts segment(cv::Point a, cv::Point b, int n, XorShift32& rng)
{
    Pts out;
    for (int i = 0; i < n; ++i) {
        const double t = static_cast<double>(i) / (n - 1);
        out.emplace_back(a.x + static_cast<int>((b.x - a.x) * t) + rng.range(-1, 2),
                         a.y + static_cast<int>((b.y - a.y) * t) + rng.range(-1, 2));
    }
    return out;
}

// VIZ: synthetic BEV scene, 540 x 540 px, ego vehicle at the bottom centre (270, 540) as in the
// 2023 node. Five object outlines (arcs and straight faces, like LiDAR returns from the visible
// side of an object) and 14 isolated noise points.
struct BevScene {
    std::vector<Pts> objects;
    Pts noise;
    Pts all;
};

inline BevScene bevScene()
{
    XorShift32 rng(540u);
    BevScene s;
    s.objects = {arc({180, 200}, 22, 200, 340, 14, rng),       // round object, front half seen
                 segment({300, 150}, {360, 150}, 16, rng),    // flat face
                 segment({380, 300}, {420, 330}, 12, rng),    // angled face
                 arc({140, 380}, 16, 180, 360, 12, rng),      // small round object
                 segment({250, 420}, {290, 420}, 10, rng)};   // short face near the ego vehicle
    Pts objectPts;
    for (const auto& o : s.objects) objectPts.insert(objectPts.end(), o.begin(), o.end());
    s.noise = isolatedPoints(14, 1.5 * kEps, objectPts, rng, {540, 540});
    s.all = shuffled(concat({objectPts, s.noise}), 3u);
    return s;
}

}  // namespace clp2026

#endif  // CLP2026_SYNTHETIC_SCENES_HPP_
