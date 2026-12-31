#include "hough_lines_processor.h"
#include <opencv2/imgproc.hpp>

std::vector<ParamDef> HoughLinesProcessor::param_defs() const {
    return {
        {"rho",           "Rho (px)",        1.f,  5.f,   1.f,  false},
        {"threshold",     "Vote Threshold",  10.f, 200.f, 80.f, true},
        {"minLineLength", "Min Length (px)", 10.f, 300.f, 50.f, true},
        {"maxLineGap",    "Max Gap (px)",    0.f,  50.f,  10.f, true},
    };
}

void HoughLinesProcessor::set_parameter(const std::string& key, float value) {
    if      (key == "rho")           rho_           = value;
    else if (key == "threshold")     threshold_     = static_cast<int>(value);
    else if (key == "minLineLength") min_line_length_ = static_cast<int>(value);
    else if (key == "maxLineGap")    max_line_gap_    = static_cast<int>(value);
}

IProcessor::Output HoughLinesProcessor::process(const cv::Mat& gray) {
    Output out;
    out.output_type = OutputType::POINT_VECTORS;

    cv::Mat blurred, edges;
    cv::GaussianBlur(gray, blurred, cv::Size(5, 5), 0);
    cv::Canny(blurred, edges, 50.0, 150.0);

    std::vector<cv::Vec4i> lines;
    cv::HoughLinesP(edges, lines, rho_, CV_PI / 180.0,
                    threshold_, min_line_length_, max_line_gap_);

    out.arrow_starts.reserve(lines.size());
    out.arrow_ends.reserve(lines.size());
    for (const auto& l : lines) {
        out.arrow_starts.emplace_back(static_cast<float>(l[0]), static_cast<float>(l[1]));
        out.arrow_ends.emplace_back(static_cast<float>(l[2]), static_cast<float>(l[3]));
    }
    return out;
}
