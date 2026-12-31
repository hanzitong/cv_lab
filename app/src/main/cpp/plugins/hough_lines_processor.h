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
    float theta_deg_       = 1.0f;   // 角度分解能 (度)。HoughLinesP にはラジアンにして渡す

    // 前段 1: cv::GaussianBlur でノイズを減らす
    int   blur_kernel_size_px_ = 5;    // 奇数。1 のときは、ほぼぼかさない
    float blur_sigma_          = 0.f;  // 0 のときは、カーネルの大きさから OpenCV が決める

    // 前段 2: cv::Canny でエッジを出す。HoughLinesP は、このエッジの画素だけを投票に使う
    float canny_threshold1_        = 50.f;
    float canny_threshold2_        = 150.f;
    int   canny_aperture_size_     = 3;
    bool  canny_l2_gradient_is_used_ = false;
};
