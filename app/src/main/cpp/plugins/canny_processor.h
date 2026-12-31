#pragma once

#include "../i_processor.h"

class CannyProcessor : public IProcessor {
public:
    std::string           name()       const override { return "Canny"; }
    OutputType            output_type() const override { return OutputType::OVERLAY_IMAGE; }
    std::vector<ParamDef> param_defs()  const override;
    void                  set_parameter(const std::string& key, float value) override;
    Output                process(const cv::Mat& gray) override;

private:
    float threshold1_   = 50.0f;
    float threshold2_   = 150.0f;
    int   aperture_size_ = 3;
};
