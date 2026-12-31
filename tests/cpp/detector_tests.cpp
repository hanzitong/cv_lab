#include <gtest/gtest.h>
#include "test_helpers.h"
#include "plugins/sift_processor.h"
#include "plugins/orb_processor.h"
#include "plugins/akaze_processor.h"
#include "plugins/canny_processor.h"
#include "plugins/morphology_processor.h"
#include "plugins/hough_lines_processor.h"
#include "plugins/hough_circles_processor.h"
#include "plugins/optical_flow_processor.h"
#include <algorithm>

// ─────────────────────────────────────────────────────────────────────────────
// 共通ヘルパー
// ─────────────────────────────────────────────────────────────────────────────

static bool allWithinBounds(const std::vector<cv::KeyPoint>& kps, int w, int h) {
    for (const auto& kp : kps)
        if (kp.pt.x < 0 || kp.pt.x >= w || kp.pt.y < 0 || kp.pt.y >= h)
            return false;
    return true;
}

// ─────────────────────────────────────────────────────────────────────────────
// ORBProcessor
// ─────────────────────────────────────────────────────────────────────────────

class ORBProcessorTest : public ::testing::Test {
protected:
    ORBProcessor proc;
    static constexpr int W = 320, H = 240;
};

TEST_F(ORBProcessorTest, Name_IsORB) {
    EXPECT_EQ("ORB", proc.name());
}

TEST_F(ORBProcessorTest, OutputType_IsKEYPOINTS) {
    EXPECT_EQ(OutputType::KEYPOINTS, proc.outputType());
}

TEST_F(ORBProcessorTest, ParamDefs_NonEmpty) {
    EXPECT_FALSE(proc.paramDefs().empty());
}

TEST_F(ORBProcessorTest, ParamDefs_AllRangesValid) {
    for (const auto& d : proc.paramDefs())
        EXPECT_LT(d.min, d.max) << "param " << d.key << " has invalid range";
}

TEST_F(ORBProcessorTest, ParamDefs_DefaultsInRange) {
    for (const auto& d : proc.paramDefs())
        EXPECT_TRUE(d.defaultValue >= d.min && d.defaultValue <= d.max)
            << "param " << d.key << " default out of range";
}

TEST_F(ORBProcessorTest, DetectsKeypointsOnCheckerboard) {
    auto out = proc.process(TestImage::checkerboard(W, H));
    EXPECT_GT(out.keypoints.size(), 0u);
}

TEST_F(ORBProcessorTest, UniformImage_ReturnsZeroOrFewKeypoints) {
    auto out = proc.process(TestImage::uniform(W, H));
    EXPECT_LT(out.keypoints.size(), 10u);
}

TEST_F(ORBProcessorTest, KeypointsAreWithinFrameBounds) {
    auto out = proc.process(TestImage::checkerboard(W, H));
    EXPECT_TRUE(allWithinBounds(out.keypoints, W, H));
}

TEST_F(ORBProcessorTest, SetParameter_nFeatures_LimitsOutput) {
    proc.setParameter("nFeatures", 10.f);
    auto out = proc.process(TestImage::checkerboard(W, H));
    EXPECT_LE(out.keypoints.size(), 10u);
}

TEST_F(ORBProcessorTest, SetParameter_nFeatures_LargerAllowsMore) {
    proc.setParameter("nFeatures", 2000.f);
    auto large = proc.process(TestImage::checkerboard(W, H)).keypoints.size();

    proc.setParameter("nFeatures", 10.f);
    auto small = proc.process(TestImage::checkerboard(W, H)).keypoints.size();

    EXPECT_GE(large, small);
}

TEST_F(ORBProcessorTest, SetParameter_UnknownKey_DoesNotCrash) {
    EXPECT_NO_THROW(proc.setParameter("nonExistentKey", 42.f));
    EXPECT_NO_THROW(proc.process(TestImage::checkerboard(W, H)));
}

TEST_F(ORBProcessorTest, MultipleProcessCalls_AreConsistent) {
    const auto img = TestImage::checkerboard(W, H);
    auto size1 = proc.process(img).keypoints.size();
    auto size2 = proc.process(img).keypoints.size();
    EXPECT_EQ(size1, size2);
}

// scaleFactor と nLevels がともに大きいとピラミッド最上段が 1px 未満になり、
// cv::resize が例外を投げていた
TEST_F(ORBProcessorTest, AllScaleAndLevelCombinations_DoNotThrow) {
    for (const auto& size : {cv::Size(64, 48), cv::Size(W, H), cv::Size(640, 480)}) {
        const auto img = TestImage::checkerboard(size.width, size.height);
        for (float scale : {1.1f, 1.5f, 2.0f}) {
            for (int levels : {1, 8, 16}) {
                proc.setParameter("scaleFactor", scale);
                proc.setParameter("nLevels", static_cast<float>(levels));
                EXPECT_NO_THROW(proc.process(img))
                    << size << " scale=" << scale << " levels=" << levels;
            }
        }
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// SIFTProcessor
// ─────────────────────────────────────────────────────────────────────────────

class SIFTProcessorTest : public ::testing::Test {
protected:
    SIFTProcessor proc;
    static constexpr int W = 320, H = 240;
};

TEST_F(SIFTProcessorTest, Name_IsSIFT) {
    EXPECT_EQ("SIFT", proc.name());
}

TEST_F(SIFTProcessorTest, OutputType_IsKEYPOINTS) {
    EXPECT_EQ(OutputType::KEYPOINTS, proc.outputType());
}

TEST_F(SIFTProcessorTest, ParamDefs_HasNFeatures) {
    auto defs = proc.paramDefs();
    auto it = std::find_if(defs.begin(), defs.end(),
        [](const ParamDef& d){ return d.key == "nFeatures"; });
    EXPECT_NE(it, defs.end());
}

TEST_F(SIFTProcessorTest, DetectsKeypointsOnCheckerboard) {
    EXPECT_GT(proc.process(TestImage::checkerboard(W, H)).keypoints.size(), 0u);
}

TEST_F(SIFTProcessorTest, UniformImage_ReturnsZeroOrFewKeypoints) {
    EXPECT_LT(proc.process(TestImage::uniform(W, H)).keypoints.size(), 10u);
}

TEST_F(SIFTProcessorTest, KeypointsAreWithinFrameBounds) {
    auto out = proc.process(TestImage::checkerboard(W, H));
    EXPECT_TRUE(allWithinBounds(out.keypoints, W, H));
}

TEST_F(SIFTProcessorTest, SetParameter_LowContrastThreshold_IncreasesCount) {
    proc.setParameter("contrastThreshold", 0.01f);
    auto low = proc.process(TestImage::checkerboard(W, H)).keypoints.size();

    proc.setParameter("contrastThreshold", 0.09f);
    auto high = proc.process(TestImage::checkerboard(W, H)).keypoints.size();

    EXPECT_GE(low, high);
}

TEST_F(SIFTProcessorTest, SetParameter_UnknownKey_DoesNotCrash) {
    EXPECT_NO_THROW(proc.setParameter("unknown", 0.f));
}

// ─────────────────────────────────────────────────────────────────────────────
// AKAZEProcessor
// ─────────────────────────────────────────────────────────────────────────────

class AKAZEProcessorTest : public ::testing::Test {
protected:
    AKAZEProcessor proc;
    static constexpr int W = 320, H = 240;
};

TEST_F(AKAZEProcessorTest, Name_IsAKAZE) {
    EXPECT_EQ("AKAZE", proc.name());
}

TEST_F(AKAZEProcessorTest, OutputType_IsKEYPOINTS) {
    EXPECT_EQ(OutputType::KEYPOINTS, proc.outputType());
}

TEST_F(AKAZEProcessorTest, DetectsKeypointsOnCheckerboard) {
    EXPECT_GT(proc.process(TestImage::checkerboard(W, H)).keypoints.size(), 0u);
}

TEST_F(AKAZEProcessorTest, UniformImage_ReturnsZeroOrFewKeypoints) {
    EXPECT_LT(proc.process(TestImage::uniform(W, H)).keypoints.size(), 10u);
}

TEST_F(AKAZEProcessorTest, SetParameter_LowThreshold_IncreasesCount) {
    proc.setParameter("threshold", 0.0001f);
    auto low = proc.process(TestImage::checkerboard(W, H)).keypoints.size();

    proc.setParameter("threshold", 0.009f);
    auto high = proc.process(TestImage::checkerboard(W, H)).keypoints.size();

    EXPECT_GE(low, high);
}

TEST_F(AKAZEProcessorTest, SetParameter_UnknownKey_DoesNotCrash) {
    EXPECT_NO_THROW(proc.setParameter("invalid", 1.f));
}

// ─────────────────────────────────────────────────────────────────────────────
// CannyProcessor
// ─────────────────────────────────────────────────────────────────────────────

class CannyProcessorTest : public ::testing::Test {
protected:
    CannyProcessor proc;
    static constexpr int W = 320, H = 240;
};

TEST_F(CannyProcessorTest, Name_IsCanny) {
    EXPECT_EQ("Canny", proc.name());
}

TEST_F(CannyProcessorTest, OutputType_IsOVERLAY_IMAGE) {
    EXPECT_EQ(OutputType::OVERLAY_IMAGE, proc.outputType());
}

TEST_F(CannyProcessorTest, ParamDefs_HasThreshold1AndThreshold2) {
    auto defs = proc.paramDefs();
    auto it1 = std::find_if(defs.begin(), defs.end(),
        [](const ParamDef& d){ return d.key == "threshold1"; });
    auto it2 = std::find_if(defs.begin(), defs.end(),
        [](const ParamDef& d){ return d.key == "threshold2"; });
    EXPECT_NE(it1, defs.end());
    EXPECT_NE(it2, defs.end());
}

TEST_F(CannyProcessorTest, Process_CheckerboardProducesEdges) {
    auto out = proc.process(TestImage::checkerboard(W, H));
    EXPECT_FALSE(out.overlayImage.empty());
    // エッジ画素（255）が存在すること
    double maxVal;
    cv::minMaxLoc(out.overlayImage, nullptr, &maxVal);
    EXPECT_GT(maxVal, 0.0);
}

TEST_F(CannyProcessorTest, Process_UniformImageProducesNoEdges) {
    auto out = proc.process(TestImage::uniform(W, H));
    EXPECT_FALSE(out.overlayImage.empty());
    double maxVal;
    cv::minMaxLoc(out.overlayImage, nullptr, &maxVal);
    EXPECT_EQ(0.0, maxVal);
}

TEST_F(CannyProcessorTest, Process_OverlayImageDimensionsMatchInput) {
    auto img = TestImage::checkerboard(W, H);
    auto out = proc.process(img);
    EXPECT_EQ(W, out.overlayImage.cols);
    EXPECT_EQ(H, out.overlayImage.rows);
}

TEST_F(CannyProcessorTest, Process_OverlayImageIsGrayscale) {
    auto out = proc.process(TestImage::checkerboard(W, H));
    EXPECT_EQ(1, out.overlayImage.channels());
    EXPECT_EQ(CV_8UC1, out.overlayImage.type());
}

TEST_F(CannyProcessorTest, Process_KeypointsAreEmpty) {
    auto out = proc.process(TestImage::checkerboard(W, H));
    EXPECT_TRUE(out.keypoints.empty());
}

TEST_F(CannyProcessorTest, SetParameter_HighThreshold2_ReducesEdges) {
    proc.setParameter("threshold2", 10.f);
    auto moreEdges = cv::countNonZero(
        proc.process(TestImage::checkerboard(W, H)).overlayImage);

    proc.setParameter("threshold2", 250.f);
    auto fewerEdges = cv::countNonZero(
        proc.process(TestImage::checkerboard(W, H)).overlayImage);

    EXPECT_GE(moreEdges, fewerEdges);
}

TEST_F(CannyProcessorTest, SetParameter_UnknownKey_DoesNotCrash) {
    EXPECT_NO_THROW(proc.setParameter("unknown", 1.f));
}

// ─────────────────────────────────────────────────────────────────────────────
// MorphologyProcessor
// ─────────────────────────────────────────────────────────────────────────────

class MorphologyProcessorTest : public ::testing::Test {
protected:
    MorphologyProcessor proc;
    static constexpr int W = 320, H = 240;
};

TEST_F(MorphologyProcessorTest, Name_IsMorphology) {
    EXPECT_EQ("Morphology", proc.name());
}

TEST_F(MorphologyProcessorTest, OutputType_IsOVERLAY_IMAGE) {
    EXPECT_EQ(OutputType::OVERLAY_IMAGE, proc.outputType());
}

TEST_F(MorphologyProcessorTest, ParamDefs_HasRequiredKeys) {
    auto defs = proc.paramDefs();
    auto has = [&](const std::string& k) {
        return std::any_of(defs.begin(), defs.end(),
            [&](const ParamDef& d){ return d.key == k; });
    };
    EXPECT_TRUE(has("operation"));
    EXPECT_TRUE(has("kernelSize"));
    EXPECT_TRUE(has("iterations"));
    EXPECT_TRUE(has("kernelShape"));
}

TEST_F(MorphologyProcessorTest, ParamDefs_AllRangesValid) {
    for (const auto& d : proc.paramDefs())
        EXPECT_LT(d.min, d.max) << "param " << d.key << " has invalid range";
}

TEST_F(MorphologyProcessorTest, Process_ReturnsNonEmptyOverlay) {
    auto out = proc.process(TestImage::checkerboard(W, H));
    EXPECT_FALSE(out.overlayImage.empty());
}

TEST_F(MorphologyProcessorTest, Process_OverlayDimensionsMatchInput) {
    auto out = proc.process(TestImage::checkerboard(W, H));
    EXPECT_EQ(W, out.overlayImage.cols);
    EXPECT_EQ(H, out.overlayImage.rows);
}

TEST_F(MorphologyProcessorTest, Process_OverlayIsGrayscale) {
    auto out = proc.process(TestImage::checkerboard(W, H));
    EXPECT_EQ(1, out.overlayImage.channels());
    EXPECT_EQ(CV_8UC1, out.overlayImage.type());
}

TEST_F(MorphologyProcessorTest, Process_KeypointsAreEmpty) {
    EXPECT_TRUE(proc.process(TestImage::checkerboard(W, H)).keypoints.empty());
}

TEST_F(MorphologyProcessorTest, Erosion_ShrinksBrightRegions) {
    proc.setParameter("operation", 0.f);   // Erosion
    proc.setParameter("kernelSize", 5.f);
    auto out = proc.process(TestImage::checkerboard(W, H));
    // 収縮後は明部ピクセルが減る → 平均輝度が元より低い or 等しい
    double meanBefore = cv::mean(TestImage::checkerboard(W, H))[0];
    double meanAfter  = cv::mean(out.overlayImage)[0];
    EXPECT_LE(meanAfter, meanBefore + 1.0);  // 浮動小数点誤差を許容
}

TEST_F(MorphologyProcessorTest, Dilation_ExpandsBrightRegions) {
    proc.setParameter("operation", 1.f);   // Dilation
    proc.setParameter("kernelSize", 5.f);
    auto out = proc.process(TestImage::checkerboard(W, H));
    double meanBefore = cv::mean(TestImage::checkerboard(W, H))[0];
    double meanAfter  = cv::mean(out.overlayImage)[0];
    EXPECT_GE(meanAfter, meanBefore - 1.0);
}

TEST_F(MorphologyProcessorTest, Gradient_CheckerboardHasEdges) {
    proc.setParameter("operation", 4.f);   // Gradient = Dilation - Erosion
    auto out = proc.process(TestImage::checkerboard(W, H));
    double maxVal;
    cv::minMaxLoc(out.overlayImage, nullptr, &maxVal);
    EXPECT_GT(maxVal, 0.0);
}

TEST_F(MorphologyProcessorTest, Gradient_UniformImageIsAllZero) {
    proc.setParameter("operation", 4.f);
    auto out = proc.process(TestImage::uniform(W, H));
    double maxVal;
    cv::minMaxLoc(out.overlayImage, nullptr, &maxVal);
    EXPECT_EQ(0.0, maxVal);
}

TEST_F(MorphologyProcessorTest, AllOperations_DoNotCrash) {
    const auto img = TestImage::checkerboard(W, H);
    for (int op = 0; op <= 6; ++op) {
        proc.setParameter("operation", static_cast<float>(op));
        EXPECT_NO_THROW(proc.process(img)) << "operation=" << op;
    }
}

TEST_F(MorphologyProcessorTest, AllKernelShapes_DoNotCrash) {
    const auto img = TestImage::checkerboard(W, H);
    for (int shape = 0; shape <= 2; ++shape) {
        proc.setParameter("kernelShape", static_cast<float>(shape));
        EXPECT_NO_THROW(proc.process(img)) << "kernelShape=" << shape;
    }
}

TEST_F(MorphologyProcessorTest, LargerKernelSize_DoesNotCrash) {
    proc.setParameter("kernelSize", 21.f);
    EXPECT_NO_THROW(proc.process(TestImage::checkerboard(W, H)));
}

TEST_F(MorphologyProcessorTest, MultipleIterations_DoNotCrash) {
    proc.setParameter("iterations", 5.f);
    EXPECT_NO_THROW(proc.process(TestImage::checkerboard(W, H)));
}

TEST_F(MorphologyProcessorTest, SetParameter_UnknownKey_DoesNotCrash) {
    EXPECT_NO_THROW(proc.setParameter("unknown", 1.f));
}

// ─────────────────────────────────────────────────────────────────────────────
// HoughLinesProcessor
// ─────────────────────────────────────────────────────────────────────────────

class HoughLinesProcessorTest : public ::testing::Test {
protected:
    HoughLinesProcessor proc;
    static constexpr int W = 320, H = 240;
};

TEST_F(HoughLinesProcessorTest, Name_IsHoughLines) {
    EXPECT_EQ("HoughLines", proc.name());
}

TEST_F(HoughLinesProcessorTest, OutputType_IsPOINT_VECTORS) {
    EXPECT_EQ(OutputType::POINT_VECTORS, proc.outputType());
}

TEST_F(HoughLinesProcessorTest, ParamDefs_HasRequiredKeys) {
    auto defs = proc.paramDefs();
    auto has = [&](const std::string& k) {
        return std::any_of(defs.begin(), defs.end(),
            [&](const ParamDef& d){ return d.key == k; });
    };
    EXPECT_TRUE(has("rho"));
    EXPECT_TRUE(has("threshold"));
    EXPECT_TRUE(has("minLineLength"));
    EXPECT_TRUE(has("maxLineGap"));
}

TEST_F(HoughLinesProcessorTest, ParamDefs_AllRangesValid) {
    for (const auto& d : proc.paramDefs())
        EXPECT_LT(d.min, d.max) << "param " << d.key << " has invalid range";
}

TEST_F(HoughLinesProcessorTest, ParamDefs_DefaultsInRange) {
    for (const auto& d : proc.paramDefs())
        EXPECT_TRUE(d.defaultValue >= d.min && d.defaultValue <= d.max)
            << "param " << d.key << " default out of range";
}

TEST_F(HoughLinesProcessorTest, Process_StripedImage_DetectsLines) {
    proc.setParameter("threshold", 30.f);
    proc.setParameter("minLineLength", 20.f);
    auto out = proc.process(TestImage::striped(W, H));
    EXPECT_GT(out.arrowStarts.size(), 0u);
}

TEST_F(HoughLinesProcessorTest, Process_UniformImage_NoLines) {
    auto out = proc.process(TestImage::uniform(W, H));
    EXPECT_EQ(out.arrowStarts.size(), 0u);
}

TEST_F(HoughLinesProcessorTest, Process_ArrowStartsEndsHaveSameSize) {
    auto out = proc.process(TestImage::checkerboard(W, H));
    EXPECT_EQ(out.arrowStarts.size(), out.arrowEnds.size());
}

TEST_F(HoughLinesProcessorTest, Process_KeypointsAndOverlayAreEmpty) {
    auto out = proc.process(TestImage::checkerboard(W, H));
    EXPECT_TRUE(out.keypoints.empty());
    EXPECT_TRUE(out.overlayImage.empty());
}

TEST_F(HoughLinesProcessorTest, SetParameter_HighThreshold_ReducesLines) {
    proc.setParameter("threshold", 10.f);
    auto more = proc.process(TestImage::checkerboard(W, H)).arrowStarts.size();

    proc.setParameter("threshold", 200.f);
    auto fewer = proc.process(TestImage::checkerboard(W, H)).arrowStarts.size();

    EXPECT_GE(more, fewer);
}

TEST_F(HoughLinesProcessorTest, SetParameter_UnknownKey_DoesNotCrash) {
    EXPECT_NO_THROW(proc.setParameter("unknown", 0.f));
    EXPECT_NO_THROW(proc.process(TestImage::checkerboard(W, H)));
}

// ─────────────────────────────────────────────────────────────────────────────
// HoughCirclesProcessor
// ─────────────────────────────────────────────────────────────────────────────

class HoughCirclesProcessorTest : public ::testing::Test {
protected:
    HoughCirclesProcessor proc;
    static constexpr int W = 320, H = 240;
};

TEST_F(HoughCirclesProcessorTest, Name_IsHoughCircles) {
    EXPECT_EQ("HoughCircles", proc.name());
}

TEST_F(HoughCirclesProcessorTest, OutputType_IsKEYPOINTS) {
    EXPECT_EQ(OutputType::KEYPOINTS, proc.outputType());
}

TEST_F(HoughCirclesProcessorTest, ParamDefs_HasRequiredKeys) {
    auto defs = proc.paramDefs();
    auto has = [&](const std::string& k) {
        return std::any_of(defs.begin(), defs.end(),
            [&](const ParamDef& d){ return d.key == k; });
    };
    EXPECT_TRUE(has("dp"));
    EXPECT_TRUE(has("minDist"));
    EXPECT_TRUE(has("param1"));
    EXPECT_TRUE(has("param2"));
    EXPECT_TRUE(has("minRadius"));
    EXPECT_TRUE(has("maxRadius"));
}

TEST_F(HoughCirclesProcessorTest, ParamDefs_AllRangesValid) {
    for (const auto& d : proc.paramDefs())
        EXPECT_LT(d.min, d.max) << "param " << d.key << " has invalid range";
}

TEST_F(HoughCirclesProcessorTest, ParamDefs_DefaultsInRange) {
    for (const auto& d : proc.paramDefs())
        EXPECT_TRUE(d.defaultValue >= d.min && d.defaultValue <= d.max)
            << "param " << d.key << " default out of range";
}

TEST_F(HoughCirclesProcessorTest, Process_CircledImage_DetectsCircle) {
    proc.setParameter("param2", 15.f);
    proc.setParameter("minRadius", 40.f);
    proc.setParameter("maxRadius", 80.f);
    auto out = proc.process(TestImage::circled(W, H));
    EXPECT_GT(out.keypoints.size(), 0u);
}

TEST_F(HoughCirclesProcessorTest, Process_UniformImage_NoCircles) {
    auto out = proc.process(TestImage::uniform(W, H));
    EXPECT_EQ(out.keypoints.size(), 0u);
}

TEST_F(HoughCirclesProcessorTest, Process_KeypointSize_IsPositive) {
    proc.setParameter("param2", 15.f);
    proc.setParameter("minRadius", 40.f);
    proc.setParameter("maxRadius", 80.f);
    auto out = proc.process(TestImage::circled(W, H));
    for (const auto& kp : out.keypoints)
        EXPECT_GT(kp.size, 0.f);
}

TEST_F(HoughCirclesProcessorTest, Process_ArrowVectorsAndOverlayAreEmpty) {
    auto out = proc.process(TestImage::circled(W, H));
    EXPECT_TRUE(out.arrowStarts.empty());
    EXPECT_TRUE(out.overlayImage.empty());
}

TEST_F(HoughCirclesProcessorTest, Process_MinRadiusAboveMaxRadius_DoesNotThrow) {
    proc.setParameter("minRadius", 150.f);
    proc.setParameter("maxRadius", 10.f);
    EXPECT_NO_THROW(proc.process(TestImage::circled(W, H)));
}

TEST_F(HoughCirclesProcessorTest, SetParameter_UnknownKey_DoesNotCrash) {
    EXPECT_NO_THROW(proc.setParameter("unknown", 0.f));
    EXPECT_NO_THROW(proc.process(TestImage::circled(W, H)));
}

// ─────────────────────────────────────────────────────────────────────────────
// OpticalFlowProcessor
// ─────────────────────────────────────────────────────────────────────────────

class OpticalFlowProcessorTest : public ::testing::Test {
protected:
    OpticalFlowProcessor proc;
    static constexpr int W = 320, H = 240;

    // 画像を (shift_x_px, shift_y_px) だけ平行移動する。空いた端は、端の画素で埋める
    static cv::Mat shift_image(const cv::Mat& source_image, float shift_x_px, float shift_y_px) {
        const cv::Mat translation_matrix =
            (cv::Mat_<double>(2, 3) << 1, 0, shift_x_px, 0, 1, shift_y_px);
        cv::Mat shifted_image;
        cv::warpAffine(source_image, shifted_image, translation_matrix, source_image.size(),
                       cv::INTER_LINEAR, cv::BORDER_REPLICATE);
        return shifted_image;
    }

    // 矢印の長さを、Arrow Scale で割って、1フレームの間の動きに戻し、その中央値を返す
    static cv::Point2f median_motion_px(const IProcessor::Output& flow_output, float arrow_scale) {
        std::vector<float> motions_x_px, motions_y_px;
        for (size_t i = 0; i < flow_output.arrowStarts.size(); ++i) {
            const cv::Point2f arrow_vector = flow_output.arrowEnds[i] - flow_output.arrowStarts[i];
            motions_x_px.push_back(arrow_vector.x / arrow_scale);
            motions_y_px.push_back(arrow_vector.y / arrow_scale);
        }
        const size_t median_index = motions_x_px.size() / 2;
        std::nth_element(motions_x_px.begin(), motions_x_px.begin() + median_index, motions_x_px.end());
        std::nth_element(motions_y_px.begin(), motions_y_px.begin() + median_index, motions_y_px.end());
        return {motions_x_px[median_index], motions_y_px[median_index]};
    }
};

TEST_F(OpticalFlowProcessorTest, Name_IsOpticalFlow) {
    EXPECT_EQ("OpticalFlow", proc.name());
}

TEST_F(OpticalFlowProcessorTest, OutputType_IsPOINT_VECTORS) {
    EXPECT_EQ(OutputType::POINT_VECTORS, proc.outputType());
}

TEST_F(OpticalFlowProcessorTest, ParamDefs_AllRangesValid) {
    for (const auto& d : proc.paramDefs()) {
        EXPECT_LT(d.min, d.max) << d.key;
        EXPECT_TRUE(d.defaultValue >= d.min && d.defaultValue <= d.max) << d.key;
    }
}

TEST_F(OpticalFlowProcessorTest, Process_FirstFrame_ReturnsNoVectors) {
    auto out = proc.process(TestImage::checkerboard(W, H));
    EXPECT_EQ(OutputType::POINT_VECTORS, out.outputType);
    EXPECT_TRUE(out.arrowStarts.empty());
}

TEST_F(OpticalFlowProcessorTest, Process_ShiftedCheckerboard_VectorsFollowShift) {
    const cv::Mat first_frame = TestImage::checkerboard(W, H);
    proc.setParameter("arrowScale", 5.f);
    proc.process(first_frame);
    auto out = proc.process(shift_image(first_frame, 3.f, 2.f));

    ASSERT_GT(out.arrowStarts.size(), 10u);
    ASSERT_EQ(out.arrowStarts.size(), out.arrowEnds.size());
    const cv::Point2f motion_px = median_motion_px(out, 5.f);
    EXPECT_NEAR(3.f, motion_px.x, 0.5f);
    EXPECT_NEAR(2.f, motion_px.y, 0.5f);
}

TEST_F(OpticalFlowProcessorTest, Process_SameFrameTwice_VectorsAreNearZero) {
    const cv::Mat frame = TestImage::checkerboard(W, H);
    proc.process(frame);
    auto out = proc.process(frame);

    ASSERT_GT(out.arrowStarts.size(), 0u);
    const cv::Point2f motion_px = median_motion_px(out, 5.f);
    EXPECT_NEAR(0.f, motion_px.x, 0.1f);
    EXPECT_NEAR(0.f, motion_px.y, 0.1f);
}

TEST_F(OpticalFlowProcessorTest, Process_FrameSizeChanged_ReturnsNoVectors) {
    proc.process(TestImage::checkerboard(W, H));
    auto out = proc.process(TestImage::checkerboard(H, W));  // 端末を回転した直後
    EXPECT_TRUE(out.arrowStarts.empty());
}

TEST_F(OpticalFlowProcessorTest, ResetFrameHistory_NextFrameReturnsNoVectors) {
    const cv::Mat frame = TestImage::checkerboard(W, H);
    proc.process(frame);
    proc.reset_frame_history();
    EXPECT_TRUE(proc.process(frame).arrowStarts.empty());
}

TEST_F(OpticalFlowProcessorTest, Process_UniformImage_ReturnsNoVectors) {
    const cv::Mat frame = TestImage::uniform(W, H);
    proc.process(frame);
    EXPECT_TRUE(proc.process(frame).arrowStarts.empty());
}

TEST_F(OpticalFlowProcessorTest, Process_EveryParameterAtMinAndMax_DoesNotThrow) {
    const cv::Mat first_frame  = TestImage::checkerboard(640, 480);
    const cv::Mat second_frame = shift_image(first_frame, 2.f, 1.f);
    for (const auto& d : proc.paramDefs()) {
        for (float extreme_value : {d.min, d.max}) {
            OpticalFlowProcessor fresh_proc;
            fresh_proc.setParameter(d.key, extreme_value);
            EXPECT_NO_THROW({
                fresh_proc.process(first_frame);
                fresh_proc.process(second_frame);
            }) << d.key << "=" << extreme_value;
        }
    }
}

TEST_F(OpticalFlowProcessorTest, SetParameter_MaxCorners_LimitsVectors) {
    const cv::Mat first_frame = TestImage::checkerboard(W, H);
    proc.setParameter("maxCorners", 20.f);
    proc.process(first_frame);
    EXPECT_LE(proc.process(shift_image(first_frame, 1.f, 1.f)).arrowStarts.size(), 20u);
}

// ─────────────────────────────────────────────────────────────────────────────
// 奇数だけを取るパラメーターのスライダーは、2 刻みで動く（issue #11）
// ─────────────────────────────────────────────────────────────────────────────

static float slider_step_of(const std::vector<ParamDef>& param_defs, const std::string& param_key) {
    for (const auto& d : param_defs)
        if (d.key == param_key) return d.slider_step;
    return -1.f;
}

TEST(OddOnlyParameterTest, CannyApertureSize_SliderStepIsTwo) {
    EXPECT_FLOAT_EQ(2.f, slider_step_of(CannyProcessor().paramDefs(), "apertureSize"));
}

TEST(OddOnlyParameterTest, MorphologyKernelSize_SliderStepIsTwo) {
    EXPECT_FLOAT_EQ(2.f, slider_step_of(MorphologyProcessor().paramDefs(), "kernelSize"));
}
