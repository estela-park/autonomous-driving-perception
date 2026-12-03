// =============================================================================
// object_detection_system.excerpt.cpp  (2026 portfolio header; the code below is from 2023)
//
// EXCERPT - not a standalone or compilable file. The 2023 lines are unchanged.
// Source: ObjectDetectionSystem.cpp of the P2 ROS node (final snapshot, July 2023), four parts:
//   A  lines 114-180, inside run(): lane position and missing-lane correction (114-133), then
//      LiDAR clustering, detections and the driveN/driveO branch (135-180);
//   B  lines 320-342: correctMissingLanes();
//   C  lines 354-502: the class-specific handlers;
//   D  lines 530-596: driveO().
// Own work: the driving-control structure that separates normal lane following (driveN) from
//   class-specific object response (driveO); the class-ID dispatch in driveO(); the handlers;
//   correctMissingLanes() (one lane missing: rebuilt from the other lane and the 450 px lane
//   width; both missing: the image centre, so the car keeps going straight); run() lines 114-133.
// Not included: the course template (node skeleton, callbacks, PID, speedControl() and the
//   template drive step inside driveN()); calibrate_image(), warp_image() and the calibration
//   values, which are a teammate's work; drawLidarPoint(). The source file is built on the
//   course template; its copyright header is not copied here because no template lines are.
// How "no detection" reached this code in the final snapshot: the detection subscriber returned
//   one [-1, -1, -1, -1, -1] box when nothing was detected, while run() was written to expect an
//   empty list. The two parts therefore used different "no object" representations. As a result
//   the empty-list branch in run() was never taken; driveO() received the -1 box, its default
//   branch called driveN(), and normal lane following kept working. This is a description of the
//   final code, not a bug fix made at the time.
// The calls to handleToyCar() and handleDynamicObs() are commented out. This file does not show
//   which handlers were active in any competition run.
// =============================================================================
        calibrate_image(mFrame, map1, map2, roi).copyTo(mCalibratedFrame);
        cv::Mat warped_image = warp_image(mCalibratedFrame);

        const auto [pointed_img, pointBEV] = drawLidarPoint(warped_image, mLidarData);
        if (mDebugging) cv::imshow("pointed", pointed_img);
        
        auto [leftPositionX, rightPositionX] = mHoughTransformLaneDetector->getLanePosition(mCalibratedFrame);

        if (mDebugging) {
            std::cout << "########DEBUGGING BEFORE POSX CORRECTION IS DONE" << std::endl;
            std::cout << "lpos: " << leftPositionX << ", rpos: " << rightPositionX 
                      << ", mpos: " << static_cast<int32_t>((leftPositionX + rightPositionX)/2 + 0.5f) 
                      << std::endl;
        }

        mMpos = correctMissingLanes(leftPositionX, rightPositionX);
        if (mDebugging) {
            std::cout << "########DEBUGGING AFTER POSX CORRECTION IS DONE" << std::endl;
            std::cout << "lpos: " << leftPositionX << ", rpos: " << rightPositionX << ", mpos: " << mMpos << std::endl;
        }

        if (!pointBEV.empty()) mCCenters = mClusterLidarPoints->getCenters(pointBEV);
        else mCCenters = std::vector<cv::Point>();

	    mBBox = mRTSubscriber->getbBox();
        if (mBBox.empty()) {
            // Without Detection Result
            driveN(mMpos);
            if (mDebugging) {
                std::cout << "No objects are being detected" << std::endl;
                std::cout << "DEBUGGING DRIVING MODE: NORMAL WITH SPEED: " << mMotorMessage.speed << ", ANGLE: " << mMotorMessage.angle << std::endl;
            }
            mPublisher.publish(mMotorMessage);
        } 
        else {
            // With Objects Detected
            int32_t mStatus = 0;

            // ## DEBUGGING
            // cv::Mat debugTmp = mAlignCamBEV->getBEVmap(mCCenters, mBBox, pointBEV);
            // cv::imshow("BEV",debugTmp);
            // cv::Mat debugTmp = mAlignCamBEV->getBEVmap(mCCenters, mBBox, mCalibratedFrame);
            // cv::imshow("IMG",debugTmp);
            // cv::waitKey(10);

            std::vector<std::pair<cv::Point, int32_t>> objBEV = mAlignCamBEV->getBEVpts(mCCenters, mBBox);
            std::vector<float> objD = getDistances(objBEV);

            // int32_t min_idx = min_element(objD.begin(), objD.end()) - objD.begin();
            // std::cout << "nearest box is " << min_idx + 1 << std::endl;
            // int32_t clsID = objBEV[min_idx].second;

            // ##DEBUGGING FILTERING WITH BOX WIDTH-->NOT OPTIMAL NEEDS ADJUSTING
            std::vector<int32_t> tmpW;
            for (std::vector<int32_t> boxT : mBBox) {
                tmpW.push_back(boxT[3]);
            }
            int32_t maxIdx = max_element(tmpW.begin(), tmpW.end()) - tmpW.begin();

            std::vector<int32_t> objoI= mBBox[maxIdx];
            if (mDebugging) {
                std::cout << "nearest box is " << maxIdx + 1 << std::endl;
                std::cout << "class id for nearest box is " << objoI[0] << std::endl;
            }
            driveO(objoI);
        }

// [2026 excerpt: end of segment A (inside run()); original lines 181-319 omitted]

template <typename PREC>
int32_t ObjectDetectionSystem<PREC>::correctMissingLanes(int32_t lpos, int32_t rpos)
{
    int32_t tmpMpos;
    if ((lpos != -1) || (rpos != -1)) 
    {
        if (lpos != -1 && rpos != -1) {
            // mLaneSpace = static_cast<int32_t>(rpos - lpos + 0.5f);
            tmpMpos = (static_cast<int32_t>((lpos + rpos) / 2));
        }
        else if (lpos == -1) 
            lpos = rpos - mLaneSpace;
        else if (rpos == -1) 
            rpos = lpos + mLaneSpace;
        tmpMpos = static_cast<int32_t>((lpos + rpos) / 2);
    } else tmpMpos = static_cast<int32_t>(mCalibratedFrame.cols / 2);

    mLpos = lpos;
    mRpos = rpos;

    return tmpMpos;
}
// [2026 excerpt: original lines 343-353 omitted]

template <typename PREC>
bool ObjectDetectionSystem<PREC>::handleDynamicObs(std::vector<float>& lidar_data)
{
    int32_t data_size = lidar_data.size();
    // int32_t chunk = static_cast<int32_t>(mDynamicAngle / 720 + 0.5f);

    std::vector<float> front_left_data = std::vector<float>(lidar_data.begin(), lidar_data.begin() + data_size/6 + 1);
    std::vector<float> front_right_data = std::vector<float>(lidar_data.begin() + data_size*5/6+1, lidar_data.end());

    int32_t cntObs = 0;

    for(int i = data_size/6 + 1; i > 0; i--) {
        float range = front_left_data.back()*200;
        front_left_data.pop_back();

        if ((range == 0.f) || (i == 0)) continue;
        if ((0.05 <= range) && (range <= 0.3)) cntObs += 1;
    }

    for(int j = 0; j < data_size/6; j++) {
        float range = front_right_data.back()*200;
        front_right_data.pop_back();

        if (range == 0.f) continue;
        if ((0.05 <= range) && (range <= 0.3)) cntObs += 1;
    }
    
    if (cntObs > 6) {
        mMotorMessage.angle = 0;
        mMotorMessage.speed = 0;
        return true;
    }
    return false;
}

template <typename PREC>
void ObjectDetectionSystem<PREC>::handleRoundabout(int32_t direction, const std::vector<int32_t>& obj)
{
    if (mDebugging) std::cout << "Handling Roundabout, FOLLOWING SINGLE LANE TO STEER" << std::endl;
    if (direction == -1) {
        if (((mLpos == -1) && (mRpos == -1)) && (obj[3] > 44)) {
            driveN(0);
            mPublisher.publish(mMotorMessage);
            ros::Duration(0.3).sleep();
            driveN(0);
        } else mMpos = mLpos + 100;
        if (mDebugging) {
            std::cout << "LEFT ROUNDING" << std::endl;
            std::cout << "width: " << obj[3] <<std::endl;
        }
    }
    else if (direction == 1) {
        if (((mLpos == -1) && (mRpos == -1)) && (obj[3] > 44)){
            driveN(640);
            mPublisher.publish(mMotorMessage);
            ros::Duration(1.0).sleep();
            driveN(640);
        } else mMpos = mRpos - 100;
        if (mDebugging) {
            std::cout << "RIGHT ROUNDING" << std::endl;
            std::cout << "width: " << obj[3] <<std::endl;
        } 
    }

    return;
}

template <typename PREC>
bool ObjectDetectionSystem<PREC>::handleHault()
{
    if (mDebugging) std::cout << "Hault Sign is Processed" << std::endl;
    if (mHoughTransformLaneDetector->getStopLineY() == -1)
    {
        // Stop Line is not visible yet in RoI
        driveN(mMpos);
        return false;
    } else {
        return true;
    }
}

template <typename PREC>
void ObjectDetectionSystem<PREC>::handleToyCar()
{
    // where to face
    int32_t orientX = static_cast<int32_t>(mCalibratedFrame.cols / 2);

    if (mDebugging) std::cout << "Detouring the toy cars" << std::endl;

    std::vector<std::vector<int32_t>> toyCars;
    for (std::vector<int32_t> tmpBox : mBBox) {
        if (tmpBox[0] == 4) toyCars.push_back(tmpBox);
    }

    int32_t numCars = toyCars.size();

    if (numCars > 1) {
        // 2 toy cars are visible
        int32_t hindCarIdx;
        if (toyCars[0][3] < toyCars[1][3]) hindCarIdx = 0;
        else hindCarIdx = 1;
        orientX = static_cast<int32_t>(toyCars[hindCarIdx][1] + toyCars[hindCarIdx][3]/2 + 0.5f) - 120;
    } else if (numCars == 1) { // 1, 0
        // only 1 toy car is visible
        if (toyCars[0][3] < 120) orientX = static_cast<int32_t>(toyCars[0][1] + toyCars[0][3]/2 + 0.5f);
    }

    mMpos = orientX;
    int32_t errorFromMid = mMpos - static_cast<int32_t>(mCalibratedFrame.cols / 2);
    errorFromMid = static_cast<PREC>(mPID->getControlOutput(errorFromMid)); 
    speedControl(errorFromMid);

    mMotorMessage.angle = std::round(errorFromMid);
    mMotorMessage.speed = std::round(mXycarSpeed);
}


template <typename PREC>
bool ObjectDetectionSystem<PREC>::handleTrafficLight(const std::vector<int32_t>& tlBox)
{
    cv::Mat roiTL;
    mCalibratedFrame(cv::Rect(tlBox[1], tlBox[2], tlBox[3], tlBox[4])).copyTo(roiTL);
    
    //##DEBUGGING
    if (mDebugging) {
        std::cout << "Traffic light is Processed" << std::endl;
        cv::imshow("handle", roiTL);
	    std::cout << "at objD file x and y min: " << tlBox[1] << ", " << tlBox[2] << std::endl;
        std::cout << "at objD file w and h: " << tlBox[3] << ", " << tlBox[3] << std::endl;
    }
	
    cv::Mat hls;
    cv::cvtColor(roiTL, hls, cv::COLOR_BGR2HLS);

    cv::Mat tmpRes;
    cv::inRange(hls, cv::Scalar(0, 200, 200), cv::Scalar(25, 255, 255), tmpRes);

    int32_t cntR = cv::countNonZero(tmpRes);

    //##DEBUGGING
    if (mDebugging) cv::imshow("handleR", tmpRes);
    
    if (cntR > 5 && tlBox[3] > 80) return true; // red light
    else {                     // green or yellow light
        driveN(mMpos);
        return false; 
    }     
}
// [2026 excerpt: original lines 503-529 omitted (speedControl, driveN: course template base)]

template <typename PREC>
void ObjectDetectionSystem<PREC>::driveO(std::vector<int32_t> nearObj)
{
    // Setting Xycar MSG according to the detected Traffic Sign
    if (nearObj[0] == 0)
    {
        handleRoundabout(-1, nearObj);
    }
    else if (nearObj[0] == 1)
    {
        handleRoundabout(1, nearObj);
    }
    else if (nearObj[0] == 2)
    {
        bool is_stop = handleHault();
        if (is_stop) {
            if (mDebugging) std::cout << "stopping for signs 2" << std::endl; 
            mMotorMessage.angle = 0;
            mMotorMessage.speed = 0;
            mPublisher.publish(mMotorMessage);
            ros::Duration(5.0).sleep();
            driveN(mMpos);
            mPublisher.publish(mMotorMessage);
            ros::Duration(1.0).sleep();
            driveN(mMpos);
        }
    }
    else if (nearObj[0] == 3)
    {
        bool is_stop = handleHault();
        if (is_stop) {
            if (mDebugging) std::cout << "stopping for signs 3" << std::endl; 
            mMotorMessage.angle = 0;
            mMotorMessage.speed = 0;
            mPublisher.publish(mMotorMessage);
            ros::Duration(5.0).sleep();
            driveN(mMpos);
            mPublisher.publish(mMotorMessage);
            ros::Duration(1.0).sleep();
            driveN(mMpos);
        }
    }
    else if (nearObj[0] == 4)
    {
        //handleToyCar();
        if (mDebugging) std::cout << "TOY CAR DETECTED" << std::endl;
        driveN(mMpos);
    }
    else if (nearObj[0] == 5)
    {
        bool is_red = handleTrafficLight(nearObj);
        if (is_red) {
            if (mDebugging) std::cout << "stopping for red light" << std::endl;
            mMotorMessage.angle = 0;
            mMotorMessage.speed = 0;
        }
    }
    else
    {
        if (mDebugging) std::cout << "NOSIGNIFICANT OBJ IS DETECTED, NORMAL DRIVING MODE IS ON" << std::endl;
        driveN(mMpos);
    }

    if (mDebugging) std::cout << "DEBUGGING DRIVING MODE: OBJECT WITH SPEED: " << mMotorMessage.speed << ", ANGLE: " << mMotorMessage.angle << std::endl;
    mPublisher.publish(mMotorMessage);
}
