#include "hough_lines_processor.h"
#include <opencv2/imgproc.hpp>

std::vector<ParamDef> HoughLinesProcessor::param_defs() const {
    return {
        {"rho",           "Rho (px)",        1.f,  5.f,   1.f,  false},
        {"threshold",     "Vote Threshold",  10.f, 200.f, 80.f, true},
        {"minLineLength", "Min Length (px)", 10.f, 300.f, 50.f, true},
        {"maxLineGap",    "Max Gap (px)",    0.f,  50.f,  10.f, true},
        {"theta",         "Theta (deg)",     0.1f, 5.f,   1.f,  false},
        // ここから下は、前段の処理（GaussianBlur → Canny）のパラメーター
        {"blurKernelSize",    "Blur Size (px)",       1.f, 15.f,  5.f,   true,  2.f},
        {"blurSigma",         "Blur Sigma",           0.f, 5.f,   0.f,   false},
        {"cannyThreshold1",   "Canny Low Threshold",  0.f, 300.f, 50.f,  false},
        {"cannyThreshold2",   "Canny High Threshold", 0.f, 300.f, 150.f, false},
        {"cannyApertureSize", "Canny Aperture Size",  3.f, 7.f,   3.f,   true,  2.f},
        // 0=L1 1=L2
        {"cannyL2gradient",   "Canny L2 Gradient",    0.f, 1.f,   0.f,   true},
    };
}

void HoughLinesProcessor::set_parameter(const std::string& key, float value) {
    if      (key == "rho")           rho_           = value;
    else if (key == "threshold")     threshold_     = static_cast<int>(value);
    else if (key == "minLineLength") min_line_length_ = static_cast<int>(value);
    else if (key == "maxLineGap")    max_line_gap_    = static_cast<int>(value);
    else if (key == "theta")         theta_deg_       = value;
    else if (key == "blurKernelSize")    blur_kernel_size_px_ = static_cast<int>(value) | 1;  // 奇数に丸める
    else if (key == "blurSigma")         blur_sigma_          = value;
    else if (key == "cannyThreshold1")   canny_threshold1_    = value;
    else if (key == "cannyThreshold2")   canny_threshold2_    = value;
    else if (key == "cannyApertureSize") canny_aperture_size_ = static_cast<int>(value) | 1;  // 奇数に丸める
    else if (key == "cannyL2gradient")   canny_l2_gradient_is_used_ = value >= 0.5f;
}

IProcessor::Output HoughLinesProcessor::process(const cv::Mat& gray) {
    Output out;
    out.output_type = OutputType::POINT_VECTORS;

    cv::Mat blurred, edges;
    cv::GaussianBlur(gray, blurred, cv::Size(blur_kernel_size_px_, blur_kernel_size_px_), blur_sigma_);
    cv::Canny(blurred, edges, canny_threshold1_, canny_threshold2_,
              canny_aperture_size_, canny_l2_gradient_is_used_);

    std::vector<cv::Vec4i> lines;
    cv::HoughLinesP(edges, lines, rho_, theta_deg_ * CV_PI / 180.0,
                    threshold_, min_line_length_, max_line_gap_);

    out.arrow_starts.reserve(lines.size());
    out.arrow_ends.reserve(lines.size());
    for (const auto& l : lines) {
        out.arrow_starts.emplace_back(static_cast<float>(l[0]), static_cast<float>(l[1]));
        out.arrow_ends.emplace_back(static_cast<float>(l[2]), static_cast<float>(l[3]));
    }
    return out;
}
