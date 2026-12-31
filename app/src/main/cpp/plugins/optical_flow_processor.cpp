#include "optical_flow_processor.h"
#include <opencv2/imgproc.hpp>
#include <opencv2/video/tracking.hpp>

std::vector<ParamDef> OpticalFlowProcessor::param_defs() const {
    return {
        {"winSize",      "Window Size (px)",  5.f,     41.f,  21.f,   true},
        {"maxLevel",     "Pyramid Levels",    0.f,     5.f,   3.f,    true},
        {"arrowScale",   "Arrow Scale",       1.f,     20.f,  5.f,    true},
        {"maxIterations",   "Max Iterations",     1.f,      50.f,   30.f,    true},
        {"epsilon",         "Epsilon (px)",       0.001f,   0.1f,   0.01f,   false},
        {"minEigThreshold", "Min Eigen Threshold", 0.00001f, 0.001f, 0.0001f, false},
        // ここから下は、前段の処理（goodFeaturesToTrack）のパラメーター
        {"maxCorners",   "Max Points",        20.f,    500.f, 150.f,  true},
        {"qualityLevel", "Corner Quality",    0.001f,  0.1f,  0.01f,  false},
        {"minDistance",  "Min Distance (px)", 1.f,     50.f,  10.f,   true},
        {"blockSize",         "Corner Block Size (px)",    2.f,    15.f,  3.f,    true},
        {"gradientSize",      "Corner Gradient Size (px)", 1.f,    7.f,   3.f,    true,  2.f},
        // 0=Shi-Tomasi 1=Harris
        {"useHarrisDetector", "Use Harris",                0.f,    1.f,   0.f,    true},
        {"harrisK",           "Harris k",                  0.01f,  0.2f,  0.04f,  false},
    };
}

void OpticalFlowProcessor::set_parameter(const std::string& key, float value) {
    if      (key == "maxCorners")   max_tracked_corners_     = static_cast<int>(value);
    else if (key == "qualityLevel") corner_quality_level_    = value;
    else if (key == "minDistance")  min_corner_distance_px_  = static_cast<int>(value);
    else if (key == "winSize")      tracking_window_size_px_ = static_cast<int>(value);
    else if (key == "maxLevel")     max_pyramid_level_       = static_cast<int>(value);
    else if (key == "arrowScale")   arrow_length_scale_      = static_cast<int>(value);
    else if (key == "maxIterations")     max_tracking_iterations_ = static_cast<int>(value);
    else if (key == "epsilon")           tracking_epsilon_px_     = value;
    else if (key == "minEigThreshold")   min_eigen_threshold_     = value;
    else if (key == "blockSize")         corner_block_size_px_    = static_cast<int>(value);
    else if (key == "gradientSize")      corner_gradient_size_px_ = static_cast<int>(value) | 1;  // 奇数に丸める
    else if (key == "useHarrisDetector") harris_detector_is_used_ = value >= 0.5f;
    else if (key == "harrisK")           harris_k_                = value;
}

void OpticalFlowProcessor::reset_frame_history() {
    previous_gray_frame_.release();
}

IProcessor::Output OpticalFlowProcessor::process(const cv::Mat& gray) {
    Output out;
    out.output_type = OutputType::POINT_VECTORS;

    // 最初のフレームと、端末の回転でフレームの大きさが変わった直後は、比べる相手がない
    const bool has_comparable_previous_frame =
        !previous_gray_frame_.empty() && previous_gray_frame_.size() == gray.size();

    if (has_comparable_previous_frame) {
        // 前のフレームでコーナーを毎回検出し直す。追跡し続けた点を使い回すより、
        // 点が画面の外に出たり、ずれが積み重なったりする心配がない
        std::vector<cv::Point2f> corners_in_previous_frame;
        cv::goodFeaturesToTrack(previous_gray_frame_, corners_in_previous_frame,
                                max_tracked_corners_, corner_quality_level_,
                                min_corner_distance_px_, cv::noArray(),
                                corner_block_size_px_, corner_gradient_size_px_,
                                harris_detector_is_used_, harris_k_);

        if (!corners_in_previous_frame.empty()) {
            std::vector<cv::Point2f> tracked_corners_in_current_frame;
            std::vector<uchar>       corner_was_tracked;
            std::vector<float>       tracking_errors;
            cv::calcOpticalFlowPyrLK(
                previous_gray_frame_, gray,
                corners_in_previous_frame, tracked_corners_in_current_frame,
                corner_was_tracked, tracking_errors,
                cv::Size(tracking_window_size_px_, tracking_window_size_px_),
                max_pyramid_level_,
                cv::TermCriteria(cv::TermCriteria::COUNT | cv::TermCriteria::EPS,
                                 max_tracking_iterations_, tracking_epsilon_px_),
                // flags は 0 にする。OPTFLOW_USE_INITIAL_FLOW は、追跡先の初期値を渡すときだけ使い、
                // OPTFLOW_LK_GET_MIN_EIGENVALS は tracking_errors の意味を変えるだけで、矢印は変わらない
                0, min_eigen_threshold_);

            out.arrow_starts.reserve(corners_in_previous_frame.size());
            out.arrow_ends.reserve(corners_in_previous_frame.size());
            for (size_t i = 0; i < corners_in_previous_frame.size(); ++i) {
                if (!corner_was_tracked[i]) continue;
                const cv::Point2f& start_point = corners_in_previous_frame[i];
                const cv::Point2f  motion_px   = tracked_corners_in_current_frame[i] - start_point;
                out.arrow_starts.push_back(start_point);
                out.arrow_ends.push_back(start_point + motion_px * static_cast<float>(arrow_length_scale_));
            }
        }
    }

    gray.copyTo(previous_gray_frame_);
    return out;
}
