#include "orb_processor.h"

#include <algorithm>

ORBProcessor::ORBProcessor() { rebuild(); }

void ORBProcessor::rebuild() {
    detector_ = cv::ORB::create(
        n_features_, scale_factor_, n_levels_, edge_thresh_,
        first_level_,
        // WTA_K は記述子を作るときだけ使う。cv_lab は記述子を作らないので、既定の値の 2 を渡す
        2,
        score_type_ == 1 ? cv::ORB::FAST_SCORE : cv::ORB::HARRIS_SCORE,
        patch_size_, fast_threshold_);
}

std::vector<ParamDef> ORBProcessor::param_defs() const {
    return {
        {"nFeatures",     "Max Features",   50.f,   2000.f, 500.f,  true},
        {"scaleFactor",   "Scale Factor",   1.1f,   2.0f,   1.2f,   false},
        {"nLevels",       "Levels",         1.f,    12.f,   8.f,    true},
        {"edgeThreshold", "Edge Threshold", 1.f,    63.f,   31.f,   true},
        {"fastThreshold", "FAST Threshold", 1.f,    60.f,   20.f,   true},
        // 拡大した画像の上で検出するので、1段上げるごとに処理の時間が大きく延びる
        {"firstLevel",    "First Level",    0.f,    2.f,    0.f,    true},
        // 0=HARRIS_SCORE 1=FAST_SCORE
        {"scoreType",     "Score Type",     0.f,    1.f,    0.f,    true},
        {"patchSize",     "Patch Size (px)", 7.f,   63.f,   31.f,   true},
    };
}

void ORBProcessor::set_parameter(const std::string& key, float value) {
    if      (key == "nFeatures")     n_features_     = static_cast<int>(value);
    else if (key == "scaleFactor")   scale_factor_   = value;
    else if (key == "nLevels")       n_levels_       = static_cast<int>(value);
    else if (key == "edgeThreshold") edge_thresh_    = static_cast<int>(value);
    else if (key == "fastThreshold") fast_threshold_ = static_cast<int>(value);
    else if (key == "firstLevel")    first_level_    = static_cast<int>(value);
    else if (key == "scoreType")     score_type_     = static_cast<int>(value);
    else if (key == "patchSize")     patch_size_     = static_cast<int>(value);
    rebuild();
}

// 画像ピラミッドの最上段が 1px 未満になると cv::resize が例外を投げるため、
// 画像サイズと scale_factor から実際に作れる段数までに制限する
int ORBProcessor::usable_levels(const cv::Size& size) const {
    const double min_side = std::min(size.width, size.height);
    int    levels = 1;
    double scale  = scale_factor_;
    while (levels < n_levels_ && min_side / scale >= 1.0) {
        ++levels;
        scale *= scale_factor_;
    }
    return levels;
}

IProcessor::Output ORBProcessor::process(const cv::Mat& gray) {
    Output out;
    out.output_type = OutputType::KEYPOINTS;
    const int levels_for_this_frame = usable_levels(gray.size());
    detector_->setNLevels(levels_for_this_frame);
    // 元の画像を置く段は、作れる段の中に収める
    detector_->setFirstLevel(std::min(first_level_, levels_for_this_frame - 1));
    detector_->detect(gray, out.keypoints);
    return out;
}
