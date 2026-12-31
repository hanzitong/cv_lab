#include "processor_registry.h"
#include "plugins/sift_processor.h"
#include "plugins/orb_processor.h"
#include "plugins/akaze_processor.h"
#include "plugins/canny_processor.h"
#include "plugins/gaussian_blur_processor.h"
#include "plugins/morphology_processor.h"
#include "plugins/hough_circles_processor.h"
#include "plugins/hough_lines_processor.h"
#include "plugins/optical_flow_processor.h"

#include <opencv2/imgproc.hpp>
#include <chrono>
#include <ctime>

namespace {

// このプロセスのすべてのスレッドが、プロセスの起動からこれまでに使った CPU の時間 [ms]。
// CLOCK_PROCESS_CPUTIME_ID を使うのは、OpenCV が処理の一部をほかのスレッド（TBB のワーカー）で
// 動かすからである。呼んだスレッドだけの時間（CLOCK_THREAD_CPUTIME_ID）では、負荷を小さく見積もる
double read_process_cpu_time_ms() {
    timespec process_cpu_time{};
    clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &process_cpu_time);
    return static_cast<double>(process_cpu_time.tv_sec) * 1000.0
         + static_cast<double>(process_cpu_time.tv_nsec) / 1.0e6;
}

}  // namespace

ProcessorRegistry::ProcessorRegistry() {
    // 登録の順が、UI のタブの並び順になる。
    // 先頭には、ほかのプラグインが前段で使う基礎の処理（GaussianBlur → Canny）を置く。
    // そのあとに、特徴量の検出のプラグインをまとめる
    register_plugin(std::make_unique<GaussianBlurProcessor>());
    register_plugin(std::make_unique<CannyProcessor>());
    register_plugin(std::make_unique<SIFTProcessor>());
    register_plugin(std::make_unique<ORBProcessor>());
    register_plugin(std::make_unique<AKAZEProcessor>());
    register_plugin(std::make_unique<OpticalFlowProcessor>());
    register_plugin(std::make_unique<HoughLinesProcessor>());
    register_plugin(std::make_unique<HoughCirclesProcessor>());
    register_plugin(std::make_unique<MorphologyProcessor>());

    // デフォルトは ORB
    current_ = find_plugin_by_name("ORB");
}

void ProcessorRegistry::register_plugin(std::unique_ptr<IProcessor> p) {
    plugins_.push_back(std::move(p));
}

IProcessor* ProcessorRegistry::find_plugin_by_name(const std::string& plugin_name) const {
    for (const auto& registered_plugin : plugins_) {
        if (registered_plugin->name() == plugin_name) return registered_plugin.get();
    }
    return nullptr;
}

std::vector<std::string> ProcessorRegistry::list_plugins() const {
    std::vector<std::string> names;
    names.reserve(plugins_.size());
    for (const auto& registered_plugin : plugins_) names.push_back(registered_plugin->name());
    return names;
}

std::vector<ParamDef> ProcessorRegistry::get_param_defs(const std::string& name) const {
    const IProcessor* found_plugin = find_plugin_by_name(name);
    return (found_plugin != nullptr) ? found_plugin->param_defs() : std::vector<ParamDef>{};
}

void ProcessorRegistry::select_plugin(const std::string& name) {
    std::lock_guard<std::mutex> lock(mutex_);
    IProcessor* found_plugin = find_plugin_by_name(name);
    if (found_plugin == nullptr || found_plugin == current_) return;
    // 前にこのプラグインを選んでいたときのフレームと、いまのフレームを比べないようにする
    found_plugin->reset_frame_history();
    current_ = found_plugin;
}

void ProcessorRegistry::set_parameter(const std::string& key, float value) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (current_) current_->set_parameter(key, value);
}

IProcessor::Output ProcessorRegistry::process_frame(
        const uint8_t* yuv, int width, int height, int rotation_degrees) {
    std::lock_guard<std::mutex> lock(mutex_);

    auto t0 = std::chrono::steady_clock::now();
    const double process_cpu_time_at_start_ms = read_process_cpu_time_ms();

    // Y平面をラップ（コピーなし）。回転が必要な場合は別バッファに書き出す（DD-14参照）
    cv::Mat src(height, width, CV_8UC1, const_cast<uint8_t*>(yuv));
    cv::Mat gray;

    switch (rotation_degrees) {
        case 90:  cv::rotate(src, gray, cv::ROTATE_90_CLOCKWISE);        break;
        case 180: cv::rotate(src, gray, cv::ROTATE_180);                  break;
        case 270: cv::rotate(src, gray, cv::ROTATE_90_COUNTERCLOCKWISE);  break;
        default:  gray = src; break;
    }

    IProcessor::Output output;
    if (current_) {
        output = current_->process(gray);
        output.output_type = current_->output_type();
    }

    auto t1 = std::chrono::steady_clock::now();
    output.processing_time_ms = std::chrono::duration<float, std::milli>(t1 - t0).count();
    // この間に、ほかの処理（Compose の描画など）が同じプロセスの中で使った CPU の時間も入る
    output.processing_cpu_time_ms =
        static_cast<float>(read_process_cpu_time_ms() - process_cpu_time_at_start_ms);

    return output;
}
