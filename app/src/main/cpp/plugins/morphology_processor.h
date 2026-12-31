#pragma once

#include "../i_processor.h"
#include <opencv2/imgproc.hpp>

class MorphologyProcessor : public IProcessor {
public:
    std::string           name()       const override { return "Morphology"; }
    OutputType            output_type() const override { return OutputType::OVERLAY_IMAGE; }
    std::vector<ParamDef> param_defs()  const override;
    void                  set_parameter(const std::string& key, float value) override;
    Output                process(const cv::Mat& gray) override;

private:
    // 0=Erosion 1=Dilation 2=Opening 3=Closing 4=Gradient 5=TopHat 6=BlackHat
    int operation_   = 4;  // デフォルト: Gradient（変化が視覚的にわかりやすい）
    // 構造要素の幅と高さ (px)。奇数に丸める
    int kernel_width_px_  = 5;
    int kernel_height_px_ = 5;
    int iterations_  = 1;
    // 0=RECT 1=CROSS 2=ELLIPSE
    int kernel_shape_ = 2;

    cv::Mat build_kernel() const;
    int     cv_morph_op()   const;
};
