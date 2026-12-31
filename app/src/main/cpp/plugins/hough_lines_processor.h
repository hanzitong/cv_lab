#pragma once

#include "../i_processor.h"

class HoughLinesProcessor : public IProcessor {
public:
    std::string           name()       const override { return "HoughLines"; }
    OutputType            output_type() const override { return OutputType::POINT_VECTORS; }
    std::vector<ParamDef> param_defs()  const override;
    void                  set_parameter(const std::string& key, float value) override;
    Output                process(const cv::Mat& gray) override;

private:
    float rho_           = 1.0f;   // 距離分解能 (px)
    int   threshold_     = 80;     // 直線と判定するための投票数
    int   min_line_length_ = 50;     // 最短ライン長 (px)
    int   max_line_gap_    = 10;     // 連結を許容するギャップ長 (px)
};
