#pragma once

#include "../i_processor.h"

// Lucas-Kanade 法のオプティカルフロー。前のフレームで検出したコーナーが、
// いまのフレームでどこへ動いたかを、矢印（POINT_VECTORS）で返す。
// ほかのプラグインと違い、前のフレームを覚えておく必要がある（DD-21）。
class OpticalFlowProcessor : public IProcessor {
public:
    std::string           name()       const override { return "OpticalFlow"; }
    OutputType            output_type() const override { return OutputType::POINT_VECTORS; }
    std::vector<ParamDef> param_defs()  const override;
    void                  set_parameter(const std::string& key, float value) override;
    Output                process(const cv::Mat& gray) override;
    void                  reset_frame_history() override;

private:
    // cv::goodFeaturesToTrack（Shi-Tomasi のコーナー検出）に渡す値
    int   max_tracked_corners_       = 150;
    float corner_quality_level_      = 0.01f;
    int   min_corner_distance_px_    = 10;
    // cv::calcOpticalFlowPyrLK に渡す値
    int   tracking_window_size_px_   = 21;
    int   max_pyramid_level_         = 3;
    // 1フレームの間の動きは数 px と小さいので、矢印をこの倍率で伸ばして描く
    int   arrow_length_scale_        = 5;

    // 前のフレームのコピー。process_frame が渡す gray は JNI の配列を指すだけなので、
    // 次のフレームまで残すには、中身をコピーしておく必要がある
    cv::Mat previous_gray_frame_;
};
