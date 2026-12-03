// =============================================================================
// subpixel_interpolation.excerpt.cpp  (2026 portfolio header; the code below is from 2023)
//
// EXCERPT - not a standalone or compilable file.
// Source: ass4_subPixel_edge.cpp, lines 90-111 (course assignment, committed 2023-05-12).
//   The lines are unchanged.
// Own work: this block. It refines the integer positions of the strongest rising and falling
//   edge to sub-pixel precision with a three-point parabola.
// Not included: the enclosing function, the edge-profile code before this block and main().
//   They were provided by the course. Names used below and defined there: roi (one row of the
//   horizontal Sobel derivative, CV_32F), maxloc/minloc and maxv/minv (from minMaxLoc on roi),
//   y2 (row index of that profile) and pts (output vector).
// See ../README.md.
// =============================================================================
    float maxA, maxB;
    maxA = roi.at<float>(maxloc.x - 1);
    maxB = roi.at<float>(maxloc.x + 1);

    // vector<Point2f> minLeft;
    // vector<Point2f> minRight;
    // minLeft.push_back(Point2f(minloc.x - 1, roi.at<float>(minloc.x - 1)));
    // minRight.push_back(Point2f(minloc.x + 1, roi.at<float>(minloc.x + 1)));
    float minA, minB;
    minA = roi.at<float>(minloc.x - 1);
    minB = roi.at<float>(minloc.x + 1);

    // for x = -b/2a at for hyperbola's vertex at y = ax^2 + bx + c
    float subMaxlocX = (maxA - maxB)/(maxA + maxB - 2*maxv)/2;
    float subMinlocX = (minA - minB)/(minA + minB - 2*minv)/2;

    // translate coord back
    subMaxlocX += maxloc.x;
    subMinlocX += minloc.x;

    pts.push_back(Point2f(subMaxlocX, y2));
    pts.push_back(Point2f(subMinlocX, y2));
