#pragma once

#include "../i_processor.h"

// cv::GaussianBlur で、フレームをぼかした画像を返す。
// HoughLines と HoughCircles が前段で使うぼかしを、単独で試すためのプラグイン。
class GaussianBlurProcessor : public IProcessor {
public:
    std::string           name()       const override { return "GaussianBlur"; }
    OutputType            output_type() const override { return OutputType::OVERLAY_IMAGE; }
    std::vector<ParamDef> param_defs()  const override;
    void                  set_parameter(const std::string& key, float value) override;
    Output                process(const cv::Mat& gray) override;

private:
    // カーネルの幅と高さ (px)。cv::GaussianBlur は、正の奇数を求める
    int   kernel_width_px_  = 9;
    int   kernel_height_px_ = 9;
    // 横と縦の標準偏差 (px)。sigma_x_ が 0 のときは、OpenCV がカーネルの大きさから決める。
    // sigma_y_ が 0 のときは、sigma_x_ と同じ値を使う
    float sigma_x_ = 0.f;
    float sigma_y_ = 0.f;
};
