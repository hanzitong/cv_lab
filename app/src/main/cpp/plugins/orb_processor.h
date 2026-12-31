#pragma once

#include "../i_processor.h"
#include <opencv2/features2d.hpp>

class ORBProcessor : public IProcessor {
public:
    ORBProcessor();
    std::string           name()       const override { return "ORB"; }
    OutputType            output_type() const override { return OutputType::KEYPOINTS; }
    std::vector<ParamDef> param_defs()  const override;
    void                  set_parameter(const std::string& key, float value) override;
    Output                process(const cv::Mat& gray) override;

private:
    void rebuild();
    int  usable_levels(const cv::Size& size) const;
    int   n_features_     = 500;
    float scale_factor_   = 1.2f;
    int   n_levels_       = 8;
    int   edge_thresh_    = 31;
    int   fast_threshold_ = 20;
    // 元の画像を置くピラミッドの段。0 より大きいと、それより上の段に、拡大した画像を置く
    int   first_level_    = 0;
    // 0=HARRIS_SCORE 1=FAST_SCORE。検出した点を、nFeatures 個に絞るときの順位の付け方
    int   score_type_     = 0;
    // 点の向きを求める範囲の大きさ (px)。キーポイントの円の大きさにもなる
    int   patch_size_     = 31;
    cv::Ptr<cv::ORB> detector_;
};
