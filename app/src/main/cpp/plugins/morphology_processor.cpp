#include "morphology_processor.h"

std::vector<ParamDef> MorphologyProcessor::param_defs() const {
    return {
        // 0=Erosion 1=Dilation 2=Opening 3=Closing 4=Gradient 5=TopHat 6=BlackHat
        {"operation",   "Operation",    0.f,  6.f,  4.f,  true},
        // 0=RECT 1=CROSS 2=ELLIPSE
        {"kernelShape", "Kernel Shape", 0.f,  2.f,  2.f,  true},
        {"kernelWidth",  "Kernel Width (px)",  1.f,  21.f, 5.f,  true,  2.f},
        {"kernelHeight", "Kernel Height (px)", 1.f,  21.f, 5.f,  true,  2.f},
        {"iterations",  "Iterations",   1.f,  5.f,  1.f,  true},
    };
}

void MorphologyProcessor::set_parameter(const std::string& key, float value) {
    if      (key == "operation")   operation_   = static_cast<int>(value);
    else if (key == "kernelShape") kernel_shape_ = static_cast<int>(value);
    else if (key == "kernelWidth")  kernel_width_px_  = static_cast<int>(value) | 1;  // 奇数に丸める
    else if (key == "kernelHeight") kernel_height_px_ = static_cast<int>(value) | 1;  // 奇数に丸める
    else if (key == "iterations")  iterations_  = static_cast<int>(value);
}

cv::Mat MorphologyProcessor::build_kernel() const {
    int shape;
    switch (kernel_shape_) {
        case 1:  shape = cv::MORPH_CROSS;   break;
        case 2:  shape = cv::MORPH_ELLIPSE; break;
        default: shape = cv::MORPH_RECT;    break;
    }
    return cv::getStructuringElement(shape, {kernel_width_px_, kernel_height_px_});
}

int MorphologyProcessor::cv_morph_op() const {
    switch (operation_) {
        case 0: return -1;             // Erosion  (erode で処理)
        case 1: return -2;             // Dilation (dilate で処理)
        case 2: return cv::MORPH_OPEN;
        case 3: return cv::MORPH_CLOSE;
        case 4: return cv::MORPH_GRADIENT;
        case 5: return cv::MORPH_TOPHAT;
        case 6: return cv::MORPH_BLACKHAT;
        default: return cv::MORPH_GRADIENT;
    }
}

IProcessor::Output MorphologyProcessor::process(const cv::Mat& gray) {
    Output out;
    out.output_type = OutputType::OVERLAY_IMAGE;

    const auto kernel = build_kernel();
    const int  op     = cv_morph_op();

    if (op == -1) {
        cv::erode(gray, out.overlay_image, kernel, {-1, -1}, iterations_);
    } else if (op == -2) {
        cv::dilate(gray, out.overlay_image, kernel, {-1, -1}, iterations_);
    } else {
        cv::morphologyEx(gray, out.overlay_image, op, kernel,
                         {-1, -1}, iterations_);
    }

    return out;
}
