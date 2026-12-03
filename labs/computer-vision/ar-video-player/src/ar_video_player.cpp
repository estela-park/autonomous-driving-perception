// TODO: If frame's descriptor matches that of reference image, augment image to where reference image used to be

#include <iostream>

#include "opencv2/opencv.hpp"
#include "opencv2/core/ocl.hpp"

using namespace std;
using namespace cv;

// reference is refered to every frame
int ref_width, ref_height;
vector<KeyPoint> refKeypoint;
Mat refDesc;

Ptr<Feature2D> feature;
// Abstract base class for 2D image feature detectors and descriptor extractors

void compute_ref(const Mat& ref);
bool match_desc(const Mat& frame, vector<Point2f>& corners);
bool validateMatch(const vector<DMatch>& matches, const vector<Point2f>& refPoints, const vector<Point2f>& frmPoints, Mat& H);
void calcHomography(const Size& toAugmentSize, const vector<Point2f> corners, Mat& H);
void generateMask(const Size& toAugmentSize, const Size& frameSize, const Mat& H, Mat& mask);

int main() {
	// Reference Image processing
    Mat ref = imread("/home/user/autoDriving/workspace/HelloCV/desert.jpg", IMREAD_GRAYSCALE);

    if (ref.empty()) {
        cerr << "image to surveil loading has failed" << endl;
        return -1;
    }

    compute_ref(ref);

    // User Camera Setting
    VideoCapture cap1(0);

    if (!cap1.isOpened()) {
        cerr << "Camera has failed to open" << endl;
        return -1;
    }

    Mat frame;

    // Image to Augment
    VideoCapture cap2("/home/user/autoDriving/workspace/HelloCV/korea.mp4");

    if (!cap2.isOpened()) {
        cerr << "Video opening has failed" << endl;
        return -1;
    }

    Mat toAugment;

    while (true){
        cap1 >> frame;
        cap2 >> toAugment;

        if (frame.empty()) {
            cerr << "Camera input has failed" << endl;
            break;
        }

        if (toAugment.empty()) {
            cerr << "Image loading has failed" << endl;
            break;
        }

		// corners: where reference image is in raw camera input || area where image should be augmented to
        vector<Point2f> corners;

        bool matchRes = match_desc(frame, corners);

        if (matchRes) {
            Size toAugmentSize(toAugment.cols, toAugment.rows);
            Size frameSize(frame.cols, frame.rows);
            Mat H2;

            calcHomography(toAugmentSize, corners, H2);

            Mat dst;
            warpPerspective(toAugment, dst, H2, frameSize);

            Mat mask;
            generateMask(toAugmentSize, frameSize, H2, mask);

            copyTo(dst, frame, mask);
        }

		imshow("frame", frame);
        if (waitKey(20) == 27) {
            break;
        }
    }

    cap1.release();
    cap2.release();

    destroyAllWindows();

    return 0;
}

void compute_ref(const Mat& ref) {
    ref_width = ref.cols;
    ref_height = ref.rows;

    feature = SIFT::create();
    // feature = ORB::create();
    feature->detectAndCompute(ref, Mat(), refKeypoint, refDesc);
}

bool match_desc(const Mat& frame, vector<Point2f>& corner) {
    vector<KeyPoint> frmKeypoint;
    Mat frmDesc;
    feature->detectAndCompute(frame, Mat(), frmKeypoint, frmDesc);

    // cv::DescriptorMatcher class reference: Abstract base class for matching keypoint descriptor
    //  > actuator
    // cv::DMatch class reference: class for matching keypoint descriptor
    //  > vector<DMatch> var is used for Output result holding
    //  + queryIdx
    //  + trainIdx
    //  + imgIdx: train image index, it works when 1:N matching scenario
    //  + distance: similarity measurement L2 norm for R vector, Hamming D for binary vector

    Ptr<DescriptorMatcher> matcher = BFMatcher::create();
    // Ptr<DescriptorMatcher> matcher = BFMatcher::create(NORM_HAMMING);

    vector<vector<DMatch>> matches;
    matcher->knnMatch(refDesc, frmDesc, matches, 2);
    // returns the finest K results, for queryDescriptor Index, has a vector size of K, element of representing distance || train Index
    // matcher->match(InputArray queryDescriptors, InputArray trainDescriptors, &matches)
    // returns the finest matching result.

    // Sorting out good matching pair between descriptor sets
    // 1. use DMatch distance
    // std::sort(matches.begin(), matches.end()); // no need for 3rd arg
    // vector<DMatch> good_matches(matches.begin(), matches.begin() + 80);// the fittest 80 matches
    // DMatch class < operator overloaded to use distance
    // 2. use knnMatch() to find matches that are meaningfully close(=closer than the second winning matching pair)
    // select only when closest_D / next_closest_D < threshold
    //      meaning the distance is decently close, not just a randomly paired results
    // vector<DMatch> good_matches;
    // for (auto& m : matches) {
    //  if (m[0].distance / m[1].distance < 0.7) {
    //      good_matches.push_back(m[0]);
    // }
    vector<DMatch> good_matches;
    for (const auto& m : matches) {
        if (m[0].distance / m[1].distance < 0.7)
            good_matches.push_back(m[0]);
    }

    vector<Point2f> pts1, pts2;
    for (size_t i = 0; i < good_matches.size(); i++) {
        pts1.push_back(refKeypoint[good_matches[i].queryIdx].pt);
        pts2.push_back(frmKeypoint[good_matches[i].trainIdx].pt);
    }

    Mat H1;
    bool evalRes = validateMatch(good_matches, pts1, pts2, H1);

    if (evalRes) {
        vector<Point2f> cornersFrom;
        cornersFrom.emplace_back(0, 0);
        cornersFrom.emplace_back(ref_width - 1.f, 0);
        cornersFrom.emplace_back(ref_width - 1.f, ref_height - 1.f);
        cornersFrom.emplace_back(0, ref_height - 1.f);

        perspectiveTransform(cornersFrom, corner, H1);
        return true;
    }
    else {
        for (int i = 0; i < 4; i++) {
            corner.emplace_back(0, 0);
        }
        return false;
    }
}

bool validateMatch(const vector<DMatch>& matches, const vector<Point2f>& refPoints, const vector<Point2f>& frmPoints, Mat& H) {
    if (refPoints.size() > 4 and frmPoints.size() > 4) {
        // when enough number of keypoints are detected to perspective transform
        Mat inliers;
        // H.dtype =CV_64FC1
        H = findHomography(refPoints, frmPoints, RANSAC, 3.0, inliers);
        // calculating homography
        //      findHomography takes more than 4 points, tolerates some errors
        //      (vector<Point2f> srcPoints, vector<Point2f> dstPoints, int method = 0,
        //              default = 0; least square method(only for inliers)
        //      RANSAC finds estimation that predicts most of the samples well, by not trying to fit outliers
        //      returns 3x3 CV_64FC1 Mat
        //      inliers: matches with small enough errors

        int num_inliers = countNonZero(inliers);

        // for ORB th=15, SIFT th=50
        if (!H.empty() and num_inliers > 50) {
            cout << "the number of inliers: " << num_inliers << endl;
            return true;
        }
        else return false;
    }
    else return false;
}

void calcHomography(const Size& toAugmentSize, const vector<Point2f> corners, Mat& H) {
    vector<Point2f> cornersFrom;
    cornersFrom.emplace_back(0, 0);
    cornersFrom.emplace_back(toAugmentSize.width - 1.f, 0);
    cornersFrom.emplace_back(toAugmentSize.width - 1.f, toAugmentSize.height - 1.f);
    cornersFrom.emplace_back(0, toAugmentSize.height - 1.f);

    H = getPerspectiveTransform(cornersFrom, corners);
}

void generateMask(const Size& toAugmentSize, const Size& frameSize, const Mat& H, Mat& mask) {
    Mat warpImg(toAugmentSize, CV_8UC3, Scalar(255, 255, 255));
    mask = Mat(frameSize, warpImg.type());

    warpPerspective(warpImg, mask, H, frameSize);
}