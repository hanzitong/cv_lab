#include "akaze_processor.h"

AKAZEProcessor::AKAZEProcessor() { rebuild(); }

void AKAZEProcessor::rebuild() {
    detector_ = cv::AKAZE::create(
        cv::AKAZE::DESCRIPTOR_MLDB, 0, 3,
        threshold_, n_octaves_, n_octave_layers_);
}

std::vector<ParamDef> AKAZEProcessor::param_defs() const {
    return {
        {"threshold",     "Threshold",     0.0001f, 0.003f, 0.001f, false},
        {"nOctaves",      "Octaves",       1.f,     5.f,   4.f,    true},
        {"nOctaveLayers", "Octave Layers", 1.f,     6.f,   4.f,    true},
    };
}

void AKAZEProcessor::set_parameter(const std::string& key, float value) {
    if      (key == "threshold")     threshold_     = value;
    else if (key == "nOctaves")      n_octaves_      = static_cast<int>(value);
    else if (key == "nOctaveLayers") n_octave_layers_ = static_cast<int>(value);
    rebuild();
}

IProcessor::Output AKAZEProcessor::process(const cv::Mat& gray) {
    Output out;
    out.output_type = OutputType::KEYPOINTS;
    detector_->detect(gray, out.keypoints);
    return out;
}
