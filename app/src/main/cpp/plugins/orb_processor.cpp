#include "orb_processor.h"

#include <algorithm>

ORBProcessor::ORBProcessor() { rebuild(); }

void ORBProcessor::rebuild() {
    detector_ = cv::ORB::create(
        nFeatures_, scaleFactor_, nLevels_, edgeThresh_,
        0, 2, cv::ORB::HARRIS_SCORE, 31, fastThreshold_);
}

std::vector<ParamDef> ORBProcessor::paramDefs() const {
    return {
        {"nFeatures",     "Max Features",   50.f,   2000.f, 500.f,  true},
        {"scaleFactor",   "Scale Factor",   1.1f,   2.0f,   1.2f,   false},
        {"nLevels",       "Levels",         1.f,    12.f,   8.f,    true},
        {"edgeThreshold", "Edge Threshold", 1.f,    63.f,   31.f,   true},
        {"fastThreshold", "FAST Threshold", 1.f,    60.f,   20.f,   true},
    };
}

void ORBProcessor::setParameter(const std::string& key, float value) {
    if      (key == "nFeatures")     nFeatures_     = static_cast<int>(value);
    else if (key == "scaleFactor")   scaleFactor_   = value;
    else if (key == "nLevels")       nLevels_       = static_cast<int>(value);
    else if (key == "edgeThreshold") edgeThresh_    = static_cast<int>(value);
    else if (key == "fastThreshold") fastThreshold_ = static_cast<int>(value);
    rebuild();
}

// 画像ピラミッドの最上段が 1px 未満になると cv::resize が例外を投げるため、
// 画像サイズと scaleFactor から実際に作れる段数までに制限する
int ORBProcessor::usableLevels(const cv::Size& size) const {
    const double minSide = std::min(size.width, size.height);
    int    levels = 1;
    double scale  = scaleFactor_;
    while (levels < nLevels_ && minSide / scale >= 1.0) {
        ++levels;
        scale *= scaleFactor_;
    }
    return levels;
}

IProcessor::Output ORBProcessor::process(const cv::Mat& gray) {
    Output out;
    out.outputType = OutputType::KEYPOINTS;
    detector_->setNLevels(usableLevels(gray.size()));
    detector_->detect(gray, out.keypoints);
    return out;
}
