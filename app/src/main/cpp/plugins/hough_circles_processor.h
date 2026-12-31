#pragma once

#include "../i_processor.h"

class HoughCirclesProcessor : public IProcessor {
public:
    std::string           name()       const override { return "HoughCircles"; }
    OutputType            output_type() const override { return OutputType::KEYPOINTS; }
    std::vector<ParamDef> param_defs()  const override;
    void                  set_parameter(const std::string& key, float value) override;
    Output                process(const cv::Mat& gray) override;

private:
    float dp_        = 1.5f;  // 解像度逆比（1=フル解像度）
    float min_dist_   = 50.f;  // 円の中心間の最小距離 (px)
    float param1_    = 100.f; // Canny の High Threshold
    float param2_    = 30.f;  // 投票閾値
    int   min_radius_ = 10;    // 最小半径 (px)
    int   max_radius_ = 200;   // 最大半径 (px)
    // 0=HOUGH_GRADIENT 1=HOUGH_GRADIENT_ALT。ALT では、param2 を 100 で割って、円らしさ（0〜1）として渡す
    int   detection_method_ = 0;

    // 前段: cv::GaussianBlur でノイズを減らす。HoughCircles は、中で Canny を使う（param1 が上のしきい値）
    int   blur_kernel_size_px_ = 9;    // 奇数
    float blur_sigma_          = 2.f;  // 0 のときは、カーネルの大きさから OpenCV が決める
};
