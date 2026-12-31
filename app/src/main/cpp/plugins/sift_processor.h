#pragma once

#include "../i_processor.h"
#include <opencv2/features2d.hpp>

class SIFTProcessor : public IProcessor {
public:
    SIFTProcessor();
    std::string           name()       const override { return "SIFT"; }
    OutputType            output_type() const override { return OutputType::KEYPOINTS; }
    std::vector<ParamDef> param_defs()  const override;
    void                  set_parameter(const std::string& key, float value) override;
    Output                process(const cv::Mat& gray) override;

private:
    void rebuild();
    int    n_features_      = 500;
    int    n_octave_layers_  = 3;
    double contrast_thresh_ = 0.04;
    double edge_thresh_     = 10.0;
    double sigma_          = 1.6;
    // true のとき、最初のオクターブの前に画像を2倍に拡大する補間を、より正確な方法にする
    bool   precise_upscale_is_enabled_ = false;
    cv::Ptr<cv::SIFT> detector_;
};
