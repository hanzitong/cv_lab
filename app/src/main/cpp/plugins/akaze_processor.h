#pragma once

#include "../i_processor.h"
#include <opencv2/features2d.hpp>

class AKAZEProcessor : public IProcessor {
public:
    AKAZEProcessor();
    std::string           name()       const override { return "AKAZE"; }
    OutputType            output_type() const override { return OutputType::KEYPOINTS; }
    std::vector<ParamDef> param_defs()  const override;
    void                  set_parameter(const std::string& key, float value) override;
    Output                process(const cv::Mat& gray) override;

private:
    void rebuild();
    float threshold_     = 0.001f;
    int   n_octaves_      = 4;
    int   n_octave_layers_ = 4;
    cv::Ptr<cv::AKAZE> detector_;
};
