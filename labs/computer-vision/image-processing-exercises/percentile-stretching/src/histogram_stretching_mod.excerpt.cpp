// =============================================================================
// histogram_stretching_mod.excerpt.cpp  (2026 portfolio header; the code below is from 2023)
//
// EXCERPT - not a standalone or compilable file.
// Source: ass3_histogram_stretching_mod.cpp, lines 49-82 (course assignment, committed
//   2023-05-12). The lines are unchanged.
// Own work: histogram_stretching_mod(). It takes gmin and gmax at the darkest and brightest
//   1 % of pixels and stretches [gmin, gmax] to [0, 255].
// Not included: calcGrayHist() (course lecture code, called below) and main().
// See ../README.md.
// =============================================================================
void histogram_stretching_mod(const Mat& src, Mat& dst) {
    // calculate histogram
    vector<float> hist = calcGrayHist(src);

    // cout << hist.size() << endl;

    int gmin = 0, gmax = 255;
    int ratio = int(src.cols * src.rows * 0.01);
    // cout << ratio << endl;

    for ( int i = 0, s = 0; i < 255; i++) {
        // find gmin that is lowest 1 %
        s += hist[i];
        //cout << hist.at<uchar>(0, i) << endl;
        if (s >= ratio) {
            gmin = i;
            break;
        }
    }

    for ( int i = 255, s = 0; i >= 0; i--) {
        // find gmin that is highest 1 %
        s += hist[i];
        if (s >= ratio) {
            gmax = i;
            break;
        }
    }
    cout << "gmin: "<< gmin << ", gmax: " << gmax << endl;

    // do the stretching with gmin and gmax
    // OutputArray==dst
    dst = (src - gmin) / (gmax - gmin) * 255;
}
