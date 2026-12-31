#include "hough_circles_processor.h"
#include <opencv2/imgproc.hpp>
#include <algorithm>

std::vector<ParamDef> HoughCirclesProcessor::param_defs() const {
    return {
        {"dp",        "DP (inv ratio)", 1.f,  3.f,   1.5f, false},
        {"minDist",   "Min Dist (px)",  10.f, 300.f, 50.f, false},
        {"param1",    "Canny High",     50.f, 300.f, 100.f,false},
        {"param2",    "Vote Threshold", 10.f, 100.f, 30.f, false},
        {"minRadius", "Min Radius (px)",0.f,  150.f, 10.f, true},
        {"maxRadius", "Max Radius (px)",10.f, 240.f, 200.f,true},
        // 0=HOUGH_GRADIENT 1=HOUGH_GRADIENT_ALT
        {"method",    "Method",         0.f,  1.f,   0.f,  true},
        // ここから下は、前段の処理（GaussianBlur）のパラメーター
        {"blurKernelSize", "Blur Size (px)", 1.f, 15.f, 9.f, true,  2.f},
        {"blurSigma",      "Blur Sigma",     0.f, 5.f,  2.f, false},
    };
}

void HoughCirclesProcessor::set_parameter(const std::string& key, float value) {
    if      (key == "dp")        dp_        = value;
    else if (key == "minDist")   min_dist_   = value;
    else if (key == "param1")    param1_    = value;
    else if (key == "param2")    param2_    = value;
    else if (key == "minRadius") min_radius_ = static_cast<int>(value);
    else if (key == "maxRadius") max_radius_ = static_cast<int>(value);
    else if (key == "method")    detection_method_ = static_cast<int>(value);
    else if (key == "blurKernelSize") blur_kernel_size_px_ = static_cast<int>(value) | 1;  // 奇数に丸める
    else if (key == "blurSigma")      blur_sigma_          = value;
}

IProcessor::Output HoughCirclesProcessor::process(const cv::Mat& gray) {
    Output out;
    out.output_type = OutputType::KEYPOINTS;

    cv::Mat blurred;
    cv::GaussianBlur(gray, blurred, cv::Size(blur_kernel_size_px_, blur_kernel_size_px_), blur_sigma_);

    std::vector<cv::Vec3f> circles;
    // Min Radius を Max Radius より大きくしたときは、Max Radius を Min Radius に合わせる。
    // スライダーは1本ずつ動くので、2本の大小を UI の側で保つことはできない
    const int effective_max_radius_px = std::max(max_radius_, min_radius_);
    // HOUGH_GRADIENT_ALT の param2 は、円らしさ（1 が完全な円）で、ふつう 0.8〜0.95 を使う。
    // 1本の Vote Threshold のスライダー（10〜100）を両方の方式で使えるように、100 で割って渡す
    const bool   alt_method_is_used     = detection_method_ == 1;
    const double param2_for_this_method = alt_method_is_used ? param2_ / 100.0 : param2_;
    cv::HoughCircles(blurred, circles,
                     alt_method_is_used ? cv::HOUGH_GRADIENT_ALT : cv::HOUGH_GRADIENT,
                     dp_, min_dist_, param1_, param2_for_this_method,
                     min_radius_, effective_max_radius_px);

    out.keypoints.reserve(circles.size());
    for (const auto& c : circles) {
        out.keypoints.emplace_back(cv::Point2f(c[0], c[1]), c[2] * 2.f);  // size = diameter
    }
    return out;
}
