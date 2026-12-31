#pragma once

#include <opencv2/core.hpp>
#include <string>
#include <vector>

enum class OutputType : int {
    KEYPOINTS     = 0,  // 円形オーバーレイ
    OVERLAY_IMAGE = 1,  // グレースケール画像（Cannyエッジ等）
    POINT_VECTORS = 2,  // 矢印（オプティカルフロー等）
};

struct ParamDef {
    std::string key;
    std::string display_name;
    float       min;
    float       max;
    float       default_value;
    bool        is_int;
    // スライダーの1目盛りの大きさ。0 のときは、is_int なら 1、そうでなければ連続にする。
    // 奇数だけを取るパラメーター（カーネルの大きさなど）では 2 にする
    float       slider_step = 0.0f;
};

class IProcessor {
public:
    struct Output {
        OutputType                output_type     = OutputType::KEYPOINTS;
        std::vector<cv::KeyPoint> keypoints;
        cv::Mat                   overlay_image;    // CV_8UC1, OVERLAY_IMAGE 用
        std::vector<cv::Point2f>  arrow_starts;     // POINT_VECTORS 用
        std::vector<cv::Point2f>  arrow_ends;
        float                     processing_time_ms = 0.0f;
        // 1フレームの処理の間に、このプロセスのすべてのスレッドが使った CPU の時間 [ms]。
        // OpenCV が処理の一部をほかのスレッドで並列に動かすと、processing_time_ms より大きくなる
        float                     processing_cpu_time_ms = 0.0f;
    };

    virtual ~IProcessor() = default;
    virtual std::string           name()       const = 0;
    virtual OutputType            output_type() const = 0;
    virtual std::vector<ParamDef> param_defs()  const = 0;
    virtual void                  set_parameter(const std::string& key, float value) = 0;
    virtual Output                process(const cv::Mat& gray) = 0;
    // 前のフレームを覚えておくプラグイン（OpticalFlow）が、覚えたフレームを捨てる。
    // ProcessorRegistry::select_plugin が、別のプラグインからこのプラグインに切り替えたときに呼ぶ。
    // 前のフレームを使わないプラグインは、上書きしなくてよい
    virtual void                  reset_frame_history() {}
};
