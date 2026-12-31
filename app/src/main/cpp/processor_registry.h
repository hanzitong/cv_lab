#pragma once

#include "i_processor.h"
#include <memory>
#include <mutex>
#include <string>

class ProcessorRegistry {
public:
    ProcessorRegistry();

    std::vector<std::string> listPlugins() const;
    std::vector<ParamDef>    getParamDefs(const std::string& name) const;

    void selectPlugin(const std::string& name);
    void setParameter(const std::string& key, float value);

    // CameraX 分析スレッドから呼ばれる
    IProcessor::Output processFrame(
        const uint8_t* yuv, int width, int height, int rotationDegrees);

private:
    // 登録した順に並べる。listPlugins() がこの順に名前を返し、UI がこの順にタブを並べる
    std::vector<std::unique_ptr<IProcessor>> plugins_;
    IProcessor* current_ = nullptr;
    mutable std::mutex mutex_;

    void registerPlugin(std::unique_ptr<IProcessor> p);
    // 見つからなければ nullptr を返す
    IProcessor* find_plugin_by_name(const std::string& plugin_name) const;
};
