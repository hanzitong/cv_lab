#include "sift_processor.h"

SIFTProcessor::SIFTProcessor() { rebuild(); }

void SIFTProcessor::rebuild() {
    detector_ = cv::SIFT::create(
        n_features_, n_octave_layers_, contrast_thresh_, edge_thresh_, sigma_
// enable_precise_upscale の引数は、OpenCV 4.8.0 で足された。それより前の版では、6つ目の引数は
// 記述子の型（int）なので、bool を渡すと例外になる。ホストテストの OpenCV（4.5.4）のための分岐
#if CV_VERSION_MAJOR > 4 || (CV_VERSION_MAJOR == 4 && CV_VERSION_MINOR >= 8)
        , precise_upscale_is_enabled_
#endif
        );
}

std::vector<ParamDef> SIFTProcessor::param_defs() const {
    return {
        {"nFeatures",         "Max Features",       0.f,    2000.f,  500.f,  true},
        {"nOctaveLayers",     "Octave Layers",      1.f,    6.f,     3.f,    true},
        {"contrastThreshold", "Contrast Threshold", 0.01f,  0.10f,   0.04f,  false},
        {"edgeThreshold",     "Edge Threshold",     2.f,    30.f,    10.f,   true},
        {"sigma",             "Sigma",              0.5f,   3.0f,    1.6f,   false},
        // 0=false 1=true
        {"enablePreciseUpscale", "Precise Upscale", 0.f,  1.f,     0.f,    true},
    };
}

void SIFTProcessor::set_parameter(const std::string& key, float value) {
    if      (key == "nFeatures")         n_features_      = static_cast<int>(value);
    else if (key == "nOctaveLayers")     n_octave_layers_  = static_cast<int>(value);
    else if (key == "contrastThreshold") contrast_thresh_ = static_cast<double>(value);
    else if (key == "edgeThreshold")     edge_thresh_     = static_cast<double>(value);
    else if (key == "sigma")             sigma_          = static_cast<double>(value);
    else if (key == "enablePreciseUpscale") precise_upscale_is_enabled_ = value >= 0.5f;
    rebuild();
}

IProcessor::Output SIFTProcessor::process(const cv::Mat& gray) {
    Output out;
    out.output_type = OutputType::KEYPOINTS;
    detector_->detect(gray, out.keypoints);
    return out;
}
