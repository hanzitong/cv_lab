#include "akaze_processor.h"

AKAZEProcessor::AKAZEProcessor() { rebuild(); }

void AKAZEProcessor::rebuild() {
    detector_ = cv::AKAZE::create(
        // 記述子の種類、大きさ、チャンネル数は、記述子を作るときだけ使う。
        // cv_lab は記述子を作らないので、既定の値を渡す
        cv::AKAZE::DESCRIPTOR_MLDB, 0, 3,
        threshold_, n_octaves_, n_octave_layers_,
        static_cast<cv::KAZE::DiffusivityType>(diffusivity_type_)
// max_points の引数は、OpenCV 4.9.0 で足された。Android の SDK（4.14.0）は 4.9.0 以降だが、
// ホストテストが使う OpenCV（Ubuntu 22.04 の apt では 4.5.4）には、この引数がない
#if CV_VERSION_MAJOR > 4 || (CV_VERSION_MAJOR == 4 && CV_VERSION_MINOR >= 9)
        , max_points_ > 0 ? max_points_ : -1
#endif
        );
}

std::vector<ParamDef> AKAZEProcessor::param_defs() const {
    return {
        {"threshold",     "Threshold",     0.0001f, 0.003f, 0.001f, false},
        {"nOctaves",      "Octaves",       1.f,     5.f,   4.f,    true},
        {"nOctaveLayers", "Octave Layers", 1.f,     6.f,   4.f,    true},
        // 0=PM_G1 1=PM_G2 2=WEICKERT 3=CHARBONNIER
        {"diffusivity",   "Diffusivity",   0.f,     3.f,   1.f,    true},
        // 0=上限なし
        {"maxPoints",     "Max Points",    0.f,     2000.f, 0.f,   true},
    };
}

void AKAZEProcessor::set_parameter(const std::string& key, float value) {
    if      (key == "threshold")     threshold_     = value;
    else if (key == "nOctaves")      n_octaves_      = static_cast<int>(value);
    else if (key == "nOctaveLayers") n_octave_layers_ = static_cast<int>(value);
    else if (key == "diffusivity")   diffusivity_type_ = static_cast<int>(value);
    else if (key == "maxPoints")     max_points_      = static_cast<int>(value);
    rebuild();
}

IProcessor::Output AKAZEProcessor::process(const cv::Mat& gray) {
    Output out;
    out.output_type = OutputType::KEYPOINTS;
    detector_->detect(gray, out.keypoints);
    return out;
}
