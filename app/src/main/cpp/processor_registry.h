#pragma once

#include "i_processor.h"
#include <memory>
#include <mutex>
#include <string>

class ProcessorRegistry {
public:
    ProcessorRegistry();

    std::vector<std::string> list_plugins() const;
    std::vector<ParamDef>    get_param_defs(const std::string& name) const;

    void select_plugin(const std::string& name);
    void set_parameter(const std::string& key, float value);

    // CameraX 分析スレッドから呼ばれる
    IProcessor::Output process_frame(
        const uint8_t* yuv, int width, int height, int rotation_degrees);

private:
    // 登録した順に並べる。list_plugins() がこの順に名前を返し、UI がこの順にタブを並べる
    std::vector<std::unique_ptr<IProcessor>> plugins_;
    IProcessor* current_ = nullptr;
    mutable std::mutex mutex_;

    void register_plugin(std::unique_ptr<IProcessor> p);
    // 見つからなければ nullptr を返す
    IProcessor* find_plugin_by_name(const std::string& plugin_name) const;
};
