#include <gtest/gtest.h>
#include <thread>
#include <atomic>
#include "test_helpers.h"
#include "processor_registry.h"

// ─────────────────────────────────────────────────────────────────────────────
// ヘルパー — cv::Mat の生データを渡す
// ─────────────────────────────────────────────────────────────────────────────

static IProcessor::Output run_frame(ProcessorRegistry& reg,
                                    const cv::Mat& gray,
                                    int rotation = 0) {
    return reg.process_frame(gray.data, gray.cols, gray.rows, rotation);
}

// ─────────────────────────────────────────────────────────────────────────────
// ProcessorRegistryTest — プラグイン一覧・選択
// ─────────────────────────────────────────────────────────────────────────────

class ProcessorRegistryTest : public ::testing::Test {
protected:
    ProcessorRegistry reg;
    static constexpr int W = 320, H = 240;
};

TEST_F(ProcessorRegistryTest, ListPlugins_NonEmpty) {
    EXPECT_FALSE(reg.list_plugins().empty());
}

TEST_F(ProcessorRegistryTest, ListPlugins_ContainsORB) {
    auto names = reg.list_plugins();
    EXPECT_NE(std::find(names.begin(), names.end(), "ORB"), names.end());
}

TEST_F(ProcessorRegistryTest, ListPlugins_ContainsSIFT) {
    auto names = reg.list_plugins();
    EXPECT_NE(std::find(names.begin(), names.end(), "SIFT"), names.end());
}

TEST_F(ProcessorRegistryTest, ListPlugins_ContainsAKAZE) {
    auto names = reg.list_plugins();
    EXPECT_NE(std::find(names.begin(), names.end(), "AKAZE"), names.end());
}

TEST_F(ProcessorRegistryTest, ListPlugins_ContainsCanny) {
    auto names = reg.list_plugins();
    EXPECT_NE(std::find(names.begin(), names.end(), "Canny"), names.end());
}

TEST_F(ProcessorRegistryTest, ListPlugins_StartsWithGaussianBlurThenCanny) {
    auto names = reg.list_plugins();
    ASSERT_GE(names.size(), 2u);
    EXPECT_EQ("GaussianBlur", names[0]);
    EXPECT_EQ("Canny", names[1]);
}

TEST_F(ProcessorRegistryTest, GetParamDefs_ORB_NonEmpty) {
    EXPECT_FALSE(reg.get_param_defs("ORB").empty());
}

TEST_F(ProcessorRegistryTest, GetParamDefs_UnknownPlugin_ReturnsEmpty) {
    EXPECT_TRUE(reg.get_param_defs("NonExistent").empty());
}

TEST_F(ProcessorRegistryTest, GetParamDefs_AllPluginsHaveValidRanges) {
    for (const auto& name : reg.list_plugins()) {
        for (const auto& d : reg.get_param_defs(name)) {
            EXPECT_LT(d.min, d.max)
                << name << "/" << d.key << ": invalid range";
            EXPECT_TRUE(d.default_value >= d.min && d.default_value <= d.max)
                << name << "/" << d.key << ": default out of range";
        }
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// ProcessorRegistryTest — 基本動作（デフォルト ORB）
// ─────────────────────────────────────────────────────────────────────────────

TEST_F(ProcessorRegistryTest, DefaultPlugin_ProcessFrame_DoesNotCrash) {
    EXPECT_NO_THROW(run_frame(reg, TestImage::checkerboard(W, H)));
}

TEST_F(ProcessorRegistryTest, DefaultPlugin_ProcessingTimeIsPositive) {
    auto out = run_frame(reg, TestImage::checkerboard(W, H));
    EXPECT_GT(out.processing_time_ms, 0.f);
}

TEST_F(ProcessorRegistryTest, AllPlugins_ProcessingCpuTimeIsNotNegative) {
    const auto checkerboard_img = TestImage::checkerboard(W, H);
    for (const auto& plugin_name : reg.list_plugins()) {
        reg.select_plugin(plugin_name);
        const auto frame_output = run_frame(reg, checkerboard_img);
        EXPECT_GE(frame_output.processing_cpu_time_ms, 0.f) << plugin_name;
    }
}

TEST_F(ProcessorRegistryTest, SIFT_ProcessingCpuTimeIsPositive) {
    // SIFT は、どの PC でも、CPU の時間が 0 にならないくらい重い
    reg.select_plugin("SIFT");
    const auto frame_output = run_frame(reg, TestImage::checkerboard(640, 480));
    EXPECT_GT(frame_output.processing_cpu_time_ms, 0.f);
}

TEST_F(ProcessorRegistryTest, DefaultPlugin_OutputTypeIsKEYPOINTS) {
    auto out = run_frame(reg, TestImage::checkerboard(W, H));
    EXPECT_EQ(OutputType::KEYPOINTS, out.output_type);
}

TEST_F(ProcessorRegistryTest, DefaultPlugin_DetectsKeypointsOnCheckerboard) {
    auto out = run_frame(reg, TestImage::checkerboard(W, H));
    EXPECT_GT(out.keypoints.size(), 0u);
}

// ─────────────────────────────────────────────────────────────────────────────
// ProcessorRegistryTest — select_plugin + output_type
// ─────────────────────────────────────────────────────────────────────────────

TEST_F(ProcessorRegistryTest, SelectPlugin_ORB_DetectsKeypoints) {
    reg.select_plugin("ORB");
    EXPECT_GT(run_frame(reg, TestImage::checkerboard(W, H)).keypoints.size(), 0u);
}

TEST_F(ProcessorRegistryTest, SelectPlugin_SIFT_DetectsKeypoints) {
    reg.select_plugin("SIFT");
    EXPECT_GT(run_frame(reg, TestImage::checkerboard(W, H)).keypoints.size(), 0u);
}

TEST_F(ProcessorRegistryTest, SelectPlugin_AKAZE_DetectsKeypoints) {
    reg.select_plugin("AKAZE");
    EXPECT_GT(run_frame(reg, TestImage::checkerboard(W, H)).keypoints.size(), 0u);
}

TEST_F(ProcessorRegistryTest, SelectPlugin_Canny_ReturnsOVERLAY_IMAGE) {
    reg.select_plugin("Canny");
    auto out = run_frame(reg, TestImage::checkerboard(W, H));
    EXPECT_EQ(OutputType::OVERLAY_IMAGE, out.output_type);
}

TEST_F(ProcessorRegistryTest, SelectPlugin_Canny_OverlayNotEmpty) {
    reg.select_plugin("Canny");
    auto out = run_frame(reg, TestImage::checkerboard(W, H));
    EXPECT_FALSE(out.overlay_image.empty());
    EXPECT_EQ(W, out.overlay_image.cols);
    EXPECT_EQ(H, out.overlay_image.rows);
}

TEST_F(ProcessorRegistryTest, SelectPlugin_OpticalFlow_ReturnsPOINT_VECTORS) {
    reg.select_plugin("OpticalFlow");
    auto out = run_frame(reg, TestImage::checkerboard(W, H));
    EXPECT_EQ(OutputType::POINT_VECTORS, out.output_type);
}

TEST_F(ProcessorRegistryTest, SelectPlugin_SwitchBackToOpticalFlow_ForgetsOldFrame) {
    reg.select_plugin("OpticalFlow");
    run_frame(reg, TestImage::checkerboard(W, H));
    reg.select_plugin("ORB");
    reg.select_plugin("OpticalFlow");
    // 切り替える前のフレームを覚えていれば、ここで矢印が出てしまう
    EXPECT_TRUE(run_frame(reg, TestImage::checkerboard(W, H)).arrow_starts.empty());
}

TEST_F(ProcessorRegistryTest, EveryParameterAtMinAndMax_DoesNotThrow) {
    // 1本のスライダーを端に動かし、ほかのスライダーは既定の値のままにする。
    // OpticalFlow は前のフレームが要るので、各組み合わせで2フレームずつ渡す
    for (int frame_width_px : {320, 640}) {
        const int frame_height_px = frame_width_px * 3 / 4;
        const cv::Mat test_frame = TestImage::checkerboard(frame_width_px, frame_height_px);
        for (const auto& plugin_name : reg.list_plugins()) {
            for (const auto& d : reg.get_param_defs(plugin_name)) {
                for (float extreme_value : {d.min, d.max}) {
                    ProcessorRegistry fresh_registry;
                    fresh_registry.select_plugin(plugin_name);
                    fresh_registry.set_parameter(d.key, extreme_value);
                    EXPECT_NO_THROW({
                        run_frame(fresh_registry, test_frame);
                        run_frame(fresh_registry, test_frame);
                    }) << plugin_name << "/" << d.key << "=" << extreme_value
                       << " at " << frame_width_px << "x" << frame_height_px;
                }
            }
        }
    }
}

TEST_F(ProcessorRegistryTest, SelectPlugin_Unknown_DoesNotCrashOrChange) {
    reg.select_plugin("ORB");
    auto before = run_frame(reg, TestImage::checkerboard(W, H)).keypoints.size();

    reg.select_plugin("NonExistent");  // 現在のプラグインは変わらない
    auto after = run_frame(reg, TestImage::checkerboard(W, H)).keypoints.size();

    EXPECT_EQ(before, after);
}

TEST_F(ProcessorRegistryTest, SelectPlugin_MultipleSwitch_DoesNotCrash) {
    auto names = reg.list_plugins();
    for (int i = 0; i < 3; ++i)
        for (const auto& n : names) {
            reg.select_plugin(n);
            EXPECT_NO_THROW(run_frame(reg, TestImage::checkerboard(W, H)));
        }
}

// ─────────────────────────────────────────────────────────────────────────────
// ProcessorRegistryTest — キーポイント境界検証
// ─────────────────────────────────────────────────────────────────────────────

TEST_F(ProcessorRegistryTest, ORB_KeypointsWithinBounds_NoRotation) {
    reg.select_plugin("ORB");
    auto out = run_frame(reg, TestImage::checkerboard(W, H), 0);
    for (const auto& kp : out.keypoints) {
        EXPECT_GE(kp.pt.x, 0.f); EXPECT_LT(kp.pt.x, W);
        EXPECT_GE(kp.pt.y, 0.f); EXPECT_LT(kp.pt.y, H);
    }
}

TEST_F(ProcessorRegistryTest, Rotation90_KeypointsWithinSwappedBounds) {
    reg.select_plugin("ORB");
    auto out = run_frame(reg, TestImage::checkerboard(W, H), 90);
    for (const auto& kp : out.keypoints) {
        EXPECT_GE(kp.pt.x, 0.f); EXPECT_LT(kp.pt.x, H);  // 回転後: 幅=H
        EXPECT_GE(kp.pt.y, 0.f); EXPECT_LT(kp.pt.y, W);  // 回転後: 高さ=W
    }
}

TEST_F(ProcessorRegistryTest, Rotation180_KeypointsWithinOriginalBounds) {
    reg.select_plugin("ORB");
    auto out = run_frame(reg, TestImage::checkerboard(W, H), 180);
    for (const auto& kp : out.keypoints) {
        EXPECT_GE(kp.pt.x, 0.f); EXPECT_LT(kp.pt.x, W);
        EXPECT_GE(kp.pt.y, 0.f); EXPECT_LT(kp.pt.y, H);
    }
}

TEST_F(ProcessorRegistryTest, Rotation270_KeypointsWithinSwappedBounds) {
    reg.select_plugin("ORB");
    auto out = run_frame(reg, TestImage::checkerboard(W, H), 270);
    for (const auto& kp : out.keypoints) {
        EXPECT_GE(kp.pt.x, 0.f); EXPECT_LT(kp.pt.x, H);
        EXPECT_GE(kp.pt.y, 0.f); EXPECT_LT(kp.pt.y, W);
    }
}

TEST_F(ProcessorRegistryTest, InvalidRotation_DoesNotCrash) {
    EXPECT_NO_THROW(run_frame(reg, TestImage::checkerboard(W, H), 45));
}

// ─────────────────────────────────────────────────────────────────────────────
// ProcessorRegistryTest — パラメーター設定
// ─────────────────────────────────────────────────────────────────────────────

TEST_F(ProcessorRegistryTest, SetParameter_nFeatures10_LimitsORBOutput) {
    reg.select_plugin("ORB");
    reg.set_parameter("nFeatures", 10.f);
    EXPECT_LE(run_frame(reg, TestImage::checkerboard(W, H)).keypoints.size(), 10u);
}

TEST_F(ProcessorRegistryTest, SetParameter_UnknownKey_DoesNotCrash) {
    EXPECT_NO_THROW(reg.set_parameter("doesNotExist", 99.f));
    EXPECT_NO_THROW(run_frame(reg, TestImage::checkerboard(W, H)));
}

TEST_F(ProcessorRegistryTest, SetParameter_Canny_HighThreshold_ReducesEdges) {
    reg.select_plugin("Canny");
    reg.set_parameter("threshold2", 10.f);
    auto more = cv::countNonZero(run_frame(reg, TestImage::checkerboard(W, H)).overlay_image);

    reg.set_parameter("threshold2", 250.f);
    auto fewer = cv::countNonZero(run_frame(reg, TestImage::checkerboard(W, H)).overlay_image);

    EXPECT_GE(more, fewer);
}

// ─────────────────────────────────────────────────────────────────────────────
// ProcessorRegistryTest — 連続・安定性
// ─────────────────────────────────────────────────────────────────────────────

TEST_F(ProcessorRegistryTest, RepeatedCalls_AreConsistent) {
    reg.select_plugin("ORB");
    const auto img = TestImage::checkerboard(W, H);
    auto count0 = run_frame(reg, img).keypoints.size();
    for (int i = 0; i < 10; ++i)
        EXPECT_EQ(count0, run_frame(reg, img).keypoints.size()) << "inconsistent at " << i;
}

TEST_F(ProcessorRegistryTest, ProcessFrame_100Frames_DoesNotCrash) {
    for (int i = 0; i < 100; ++i)
        EXPECT_NO_THROW(run_frame(reg, TestImage::checkerboard(W, H)));
}

// ─────────────────────────────────────────────────────────────────────────────
// ProcessorRegistryTest — スレッドセーフティ
// ─────────────────────────────────────────────────────────────────────────────

TEST_F(ProcessorRegistryTest, ThreadSafety_ConcurrentSetAndProcess) {
    reg.select_plugin("ORB");
    std::atomic<bool> stop{false};
    std::atomic<int>  crashes{0};
    const auto img = TestImage::checkerboard(W, H);

    std::thread producer([&]() {
        while (!stop.load()) {
            try { run_frame(reg, img); }
            catch (...) { crashes++; }
            // フレームの間に休む。std::mutex は待っている順にロックを渡さないので、休まずに
            // process_frame を呼び続けると、このスレッドがロックを取り直し続け、set_parameter を
            // 呼ぶ側のスレッドがロックを取れずに、テストが終わらない（issue #17）。
            // 実際のアプリでも、カメラのフレームは間を空けて届く。
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
    });

    for (int i = 0; i < 50; ++i) {
        reg.set_parameter("nFeatures", static_cast<float>(100 + i));
        if (i % 10 == 0) {
            auto names = reg.list_plugins();
            reg.select_plugin(names[i % names.size()]);
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }

    stop = true;
    producer.join();
    EXPECT_EQ(0, crashes.load()) << "Concurrent access caused a crash/exception";
}

TEST_F(ProcessorRegistryTest, ThreadSafety_TwoProcessFrameThreads) {
    reg.select_plugin("ORB");
    const auto img = TestImage::checkerboard(W, H);
    std::atomic<int> crashes{0};

    auto worker = [&]() {
        for (int i = 0; i < 30; ++i) {
            try { run_frame(reg, img); }
            catch (...) { crashes++; }
        }
    };

    std::thread t1(worker), t2(worker);
    t1.join(); t2.join();
    EXPECT_EQ(0, crashes.load());
}
