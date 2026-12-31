#include "gaussian_blur_processor.h"
#include <opencv2/imgproc.hpp>

std::vector<ParamDef> GaussianBlurProcessor::param_defs() const {
    return {
        {"kernelWidth",  "Kernel Width (px)",  1.f, 31.f, 9.f, true,  2.f},
        {"kernelHeight", "Kernel Height (px)", 1.f, 31.f, 9.f, true,  2.f},
        // 0 のときは、カーネルの大きさから決める
        {"sigmaX",       "Sigma X",            0.f, 10.f, 0.f, false},
        // 0 のときは、Sigma X と同じ値を使う
        {"sigmaY",       "Sigma Y",            0.f, 10.f, 0.f, false},
    };
}

void GaussianBlurProcessor::set_parameter(const std::string& key, float value) {
    if      (key == "kernelWidth")  kernel_width_px_  = static_cast<int>(value) | 1;  // 奇数に丸める
    else if (key == "kernelHeight") kernel_height_px_ = static_cast<int>(value) | 1;  // 奇数に丸める
    else if (key == "sigmaX")       sigma_x_          = value;
    else if (key == "sigmaY")       sigma_y_          = value;
}

IProcessor::Output GaussianBlurProcessor::process(const cv::Mat& gray) {
    Output out;
    out.output_type = OutputType::OVERLAY_IMAGE;
    cv::GaussianBlur(gray, out.overlay_image,
                     cv::Size(kernel_width_px_, kernel_height_px_), sigma_x_, sigma_y_);
    return out;
}
