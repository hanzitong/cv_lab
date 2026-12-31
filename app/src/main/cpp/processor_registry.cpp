#include "processor_registry.h"
#include "plugins/sift_processor.h"
#include "plugins/orb_processor.h"
#include "plugins/akaze_processor.h"
#include "plugins/canny_processor.h"
#include "plugins/morphology_processor.h"
#include "plugins/hough_circles_processor.h"
#include "plugins/hough_lines_processor.h"
#include "plugins/optical_flow_processor.h"

#include <opencv2/imgproc.hpp>
#include <chrono>

ProcessorRegistry::ProcessorRegistry() {
    // 登録の順が、UI のタブの並び順になる。特徴量の検出のプラグインを先にまとめる
    registerPlugin(std::make_unique<SIFTProcessor>());
    registerPlugin(std::make_unique<ORBProcessor>());
    registerPlugin(std::make_unique<AKAZEProcessor>());
    registerPlugin(std::make_unique<OpticalFlowProcessor>());
    registerPlugin(std::make_unique<CannyProcessor>());
    registerPlugin(std::make_unique<HoughLinesProcessor>());
    registerPlugin(std::make_unique<HoughCirclesProcessor>());
    registerPlugin(std::make_unique<MorphologyProcessor>());

    // デフォルトは ORB
    current_ = find_plugin_by_name("ORB");
}

void ProcessorRegistry::registerPlugin(std::unique_ptr<IProcessor> p) {
    plugins_.push_back(std::move(p));
}

IProcessor* ProcessorRegistry::find_plugin_by_name(const std::string& plugin_name) const {
    for (const auto& registered_plugin : plugins_) {
        if (registered_plugin->name() == plugin_name) return registered_plugin.get();
    }
    return nullptr;
}

std::vector<std::string> ProcessorRegistry::listPlugins() const {
    std::vector<std::string> names;
    names.reserve(plugins_.size());
    for (const auto& registered_plugin : plugins_) names.push_back(registered_plugin->name());
    return names;
}

std::vector<ParamDef> ProcessorRegistry::getParamDefs(const std::string& name) const {
    const IProcessor* found_plugin = find_plugin_by_name(name);
    return (found_plugin != nullptr) ? found_plugin->paramDefs() : std::vector<ParamDef>{};
}

void ProcessorRegistry::selectPlugin(const std::string& name) {
    std::lock_guard<std::mutex> lock(mutex_);
    IProcessor* found_plugin = find_plugin_by_name(name);
    if (found_plugin == nullptr || found_plugin == current_) return;
    // 前にこのプラグインを選んでいたときのフレームと、いまのフレームを比べないようにする
    found_plugin->reset_frame_history();
    current_ = found_plugin;
}

void ProcessorRegistry::setParameter(const std::string& key, float value) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (current_) current_->setParameter(key, value);
}

IProcessor::Output ProcessorRegistry::processFrame(
        const uint8_t* yuv, int width, int height, int rotationDegrees) {
    std::lock_guard<std::mutex> lock(mutex_);

    auto t0 = std::chrono::steady_clock::now();

    // Y平面をラップ（コピーなし）。回転が必要な場合は別バッファに書き出す（DD-14参照）
    cv::Mat src(height, width, CV_8UC1, const_cast<uint8_t*>(yuv));
    cv::Mat gray;

    switch (rotationDegrees) {
        case 90:  cv::rotate(src, gray, cv::ROTATE_90_CLOCKWISE);        break;
        case 180: cv::rotate(src, gray, cv::ROTATE_180);                  break;
        case 270: cv::rotate(src, gray, cv::ROTATE_90_COUNTERCLOCKWISE);  break;
        default:  gray = src; break;
    }

    IProcessor::Output output;
    if (current_) {
        output = current_->process(gray);
        output.outputType = current_->outputType();
    }

    auto t1 = std::chrono::steady_clock::now();
    output.processingTimeMs = std::chrono::duration<float, std::milli>(t1 - t0).count();

    return output;
}
