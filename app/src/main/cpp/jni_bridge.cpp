#include <jni.h>
#include <android/log.h>
#include "processor_registry.h"

#include <cstring>
#include <exception>
#include <mutex>
#include <shared_mutex>
#include <string>

#define LOG_TAG "cv_lab"
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO,  LOG_TAG, __VA_ARGS__)

static ProcessorRegistry* g_registry = nullptr;

// g_registry と g_output_class の寿命を守るロック（DD-18参照）。
// init / destroy は排他ロック、それ以外の JNI 関数は共有ロックを取る。
// これにより destroy は処理中のフレームが終わるまで待ってから解放する。
static std::shared_mutex g_lifetime_mutex;

// ProcessOutput のクラス参照とコンストラクタ ID をキャッシュ（DD-13参照）
static jclass    g_output_class = nullptr;
static jmethodID g_output_ctor  = nullptr;

// "(I[F[F[FI[BII[F[F[F[FFF)V"
// = output_type, kp_x, kp_y, kp_sz, kp_count, ov_pixels, ov_w, ov_h,
//   as_x, as_y, ae_x, ae_y, processing_time_ms, processing_cpu_time_ms
static constexpr char kOutputCtorSig[] =
    "(I[F[F[FI[BII[F[F[F[FFF)V";

static void cache_output_class(JNIEnv* env) {
    jclass local = env->FindClass(
        "com/hanzitong/cvlab/jni/ProcessOutput");
    if (!local) {
        LOGE("ProcessOutput class not found — check package name");
        return;
    }
    g_output_class = reinterpret_cast<jclass>(env->NewGlobalRef(local));
    env->DeleteLocalRef(local);

    g_output_ctor = env->GetMethodID(g_output_class, "<init>", kOutputCtorSig);
    if (!g_output_ctor) {
        LOGE("ProcessOutput constructor not found — check signature");
    }
}

static void throw_java(JNIEnv* env, const char* class_name, const char* message) {
    jclass cls = env->FindClass(class_name);
    if (!cls) return;  // FindClass が送出した例外をそのまま伝える
    env->ThrowNew(cls, message);
    env->DeleteLocalRef(cls);
}

// float_array にデータを書き込むユーティリティ
static void fill_float_array(JNIEnv* env, jfloatArray arr, const float* data, int n) {
    if (n > 0) env->SetFloatArrayRegion(arr, 0, n, data);
}

extern "C" {

JNIEXPORT void JNICALL
Java_com_hanzitong_cvlab_jni_ProcessorJni_init(JNIEnv* env, jobject) {
    std::unique_lock<std::shared_mutex> lifetime(g_lifetime_mutex);
    if (g_registry) {
        LOGI("init called while already initialized — reinitializing");
        delete g_registry;
        g_registry = nullptr;
        if (g_output_class) {
            env->DeleteGlobalRef(g_output_class);
            g_output_class = nullptr;
            g_output_ctor  = nullptr;
        }
    }
    g_registry = new ProcessorRegistry();
    cache_output_class(env);
    LOGI("ProcessorRegistry initialized");
}

JNIEXPORT void JNICALL
Java_com_hanzitong_cvlab_jni_ProcessorJni_destroy(JNIEnv* env, jobject) {
    std::unique_lock<std::shared_mutex> lifetime(g_lifetime_mutex);
    delete g_registry;
    g_registry = nullptr;

    if (g_output_class) {
        env->DeleteGlobalRef(g_output_class);
        g_output_class = nullptr;
        g_output_ctor  = nullptr;
    }
    LOGI("ProcessorRegistry destroyed");
}

// プラグイン一覧を String[] として返す
JNIEXPORT jobjectArray JNICALL
Java_com_hanzitong_cvlab_jni_ProcessorJni_listPlugins(JNIEnv* env, jobject) {
    std::shared_lock<std::shared_mutex> lifetime(g_lifetime_mutex);
    if (!g_registry) return env->NewObjectArray(0, env->FindClass("java/lang/String"), nullptr);

    auto names = g_registry->list_plugins();
    jclass str_class = env->FindClass("java/lang/String");
    jobjectArray arr = env->NewObjectArray(static_cast<jsize>(names.size()), str_class, nullptr);

    for (int i = 0; i < static_cast<int>(names.size()); ++i) {
        jstring s = env->NewStringUTF(names[i].c_str());
        env->SetObjectArrayElement(arr, i, s);
        env->DeleteLocalRef(s);
    }
    env->DeleteLocalRef(str_class);
    return arr;
}

// プラグインのパラメーター定義を "key|displayName|min|max|default|isInt|sliderStep" 形式で返す
JNIEXPORT jobjectArray JNICALL
Java_com_hanzitong_cvlab_jni_ProcessorJni_getPluginDefs(
        JNIEnv* env, jobject, jstring jname) {
    std::shared_lock<std::shared_mutex> lifetime(g_lifetime_mutex);
    const char* cname = env->GetStringUTFChars(jname, nullptr);
    auto defs = g_registry ? g_registry->get_param_defs(cname ? cname : "") : std::vector<ParamDef>{};
    if (cname) env->ReleaseStringUTFChars(jname, cname);

    jclass str_class = env->FindClass("java/lang/String");
    jobjectArray arr = env->NewObjectArray(static_cast<jsize>(defs.size()), str_class, nullptr);

    for (int i = 0; i < static_cast<int>(defs.size()); ++i) {
        const auto& d = defs[i];
        // %g 形式で不要なゼロを除去し、Kotlin の toFloat() で読める文字列を生成
        char buf[256];
        std::snprintf(buf, sizeof(buf), "%s|%s|%g|%g|%g|%d|%g",
            d.key.c_str(), d.display_name.c_str(),
            d.min, d.max, d.default_value, d.is_int ? 1 : 0, d.slider_step);
        jstring s = env->NewStringUTF(buf);
        env->SetObjectArrayElement(arr, i, s);
        env->DeleteLocalRef(s);
    }
    env->DeleteLocalRef(str_class);
    return arr;
}

JNIEXPORT void JNICALL
Java_com_hanzitong_cvlab_jni_ProcessorJni_selectPlugin(
        JNIEnv* env, jobject, jstring jname) {
    std::shared_lock<std::shared_mutex> lifetime(g_lifetime_mutex);
    if (!g_registry) return;
    const char* name = env->GetStringUTFChars(jname, nullptr);
    if (name) {
        g_registry->select_plugin(name);
        env->ReleaseStringUTFChars(jname, name);
    }
}

JNIEXPORT void JNICALL
Java_com_hanzitong_cvlab_jni_ProcessorJni_setParameter(
        JNIEnv* env, jobject, jstring jkey, jfloat value) {
    std::shared_lock<std::shared_mutex> lifetime(g_lifetime_mutex);
    if (!g_registry) return;
    const char* key = env->GetStringUTFChars(jkey, nullptr);
    if (key) {
        // UI スレッドから呼ばれるため、失敗しても Java 例外にはせず直前の設定で続行する
        try {
            g_registry->set_parameter(key, value);
        } catch (const std::exception& e) {
            LOGE("setParameter(%s, %g) failed: %s", key, value, e.what());
        }
        env->ReleaseStringUTFChars(jkey, key);
    }
}

JNIEXPORT jobject JNICALL
Java_com_hanzitong_cvlab_jni_ProcessorJni_processFrame(
        JNIEnv* env, jobject,
        jbyteArray yuv_bytes, jint width, jint height, jint rotation_degrees) {
    std::shared_lock<std::shared_mutex> lifetime(g_lifetime_mutex);

    if (!g_registry || !g_output_class || !g_output_ctor) {
        LOGE("processFrame called before init or class cache is broken");
        throw_java(env, "java/lang/IllegalStateException",
                  "ProcessorJni is not initialized");
        return nullptr;
    }

    jbyte* yuv = env->GetByteArrayElements(yuv_bytes, nullptr);
    if (!yuv) {
        LOGE("GetByteArrayElements failed");
        return nullptr;
    }

    // C++ 例外が JNI 境界を越えるとプロセスごと終了するため、ここで Java 例外に変換する。
    // 呼び出し側（CameraPreview.analyzeFrame）はそのフレームだけを破棄して続行する（DD-19参照）
    IProcessor::Output r;
    try {
        r = g_registry->process_frame(
            reinterpret_cast<uint8_t*>(yuv), width, height, rotation_degrees);
    } catch (const std::exception& e) {
        env->ReleaseByteArrayElements(yuv_bytes, yuv, JNI_ABORT);
        LOGE("processFrame failed: %s", e.what());
        throw_java(env, "java/lang/RuntimeException", e.what());
        return nullptr;
    }
    env->ReleaseByteArrayElements(yuv_bytes, yuv, JNI_ABORT);

    // 各フィールドを初期化（使わない型は空配列）
    jfloatArray kp_x  = env->NewFloatArray(0);
    jfloatArray kp_y  = env->NewFloatArray(0);
    jfloatArray kp_sz = env->NewFloatArray(0);
    jbyteArray  ov_px = env->NewByteArray(0);
    jfloatArray as_x  = env->NewFloatArray(0);
    jfloatArray as_y  = env->NewFloatArray(0);
    jfloatArray ae_x  = env->NewFloatArray(0);
    jfloatArray ae_y  = env->NewFloatArray(0);
    jint kp_count = 0, ov_w = 0, ov_h = 0;
    jint out_type = static_cast<jint>(r.output_type);

    switch (r.output_type) {
        case OutputType::KEYPOINTS: {
            int n = static_cast<int>(r.keypoints.size());
            kp_count = n;
            if (n > 0) {
                std::vector<float> xs(n), ys(n), ss(n);
                for (int i = 0; i < n; ++i) {
                    xs[i] = r.keypoints[i].pt.x;
                    ys[i] = r.keypoints[i].pt.y;
                    ss[i] = r.keypoints[i].size;
                }
                env->DeleteLocalRef(kp_x);  kp_x = env->NewFloatArray(n);
                env->DeleteLocalRef(kp_y);  kp_y = env->NewFloatArray(n);
                env->DeleteLocalRef(kp_sz); kp_sz = env->NewFloatArray(n);
                fill_float_array(env, kp_x,  xs.data(), n);
                fill_float_array(env, kp_y,  ys.data(), n);
                fill_float_array(env, kp_sz, ss.data(), n);
            }
            break;
        }
        case OutputType::OVERLAY_IMAGE: {
            if (!r.overlay_image.empty() && r.overlay_image.isContinuous()) {
                ov_w = r.overlay_image.cols;
                ov_h = r.overlay_image.rows;
                int len = ov_w * ov_h;
                env->DeleteLocalRef(ov_px);
                ov_px = env->NewByteArray(len);
                env->SetByteArrayRegion(ov_px, 0, len,
                    reinterpret_cast<const jbyte*>(r.overlay_image.data));
            }
            break;
        }
        case OutputType::POINT_VECTORS: {
            int n = static_cast<int>(r.arrow_starts.size());
            if (n > 0 && n == static_cast<int>(r.arrow_ends.size())) {
                std::vector<float> sxv(n), syv(n), exv(n), eyv(n);
                for (int i = 0; i < n; ++i) {
                    sxv[i] = r.arrow_starts[i].x; syv[i] = r.arrow_starts[i].y;
                    exv[i] = r.arrow_ends[i].x;   eyv[i] = r.arrow_ends[i].y;
                }
                env->DeleteLocalRef(as_x); as_x = env->NewFloatArray(n);
                env->DeleteLocalRef(as_y); as_y = env->NewFloatArray(n);
                env->DeleteLocalRef(ae_x); ae_x = env->NewFloatArray(n);
                env->DeleteLocalRef(ae_y); ae_y = env->NewFloatArray(n);
                fill_float_array(env, as_x, sxv.data(), n);
                fill_float_array(env, as_y, syv.data(), n);
                fill_float_array(env, ae_x, exv.data(), n);
                fill_float_array(env, ae_y, eyv.data(), n);
            }
            break;
        }
    }

    jobject result = env->NewObject(g_output_class, g_output_ctor,
        out_type, kp_x, kp_y, kp_sz, kp_count,
        ov_px, ov_w, ov_h,
        as_x, as_y, ae_x, ae_y,
        r.processing_time_ms, r.processing_cpu_time_ms);

    env->DeleteLocalRef(kp_x);
    env->DeleteLocalRef(kp_y);
    env->DeleteLocalRef(kp_sz);
    env->DeleteLocalRef(ov_px);
    env->DeleteLocalRef(as_x);
    env->DeleteLocalRef(as_y);
    env->DeleteLocalRef(ae_x);
    env->DeleteLocalRef(ae_y);

    return result;
}

} // extern "C"
