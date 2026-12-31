package com.hanzitong.cvlab.jni

/**
 * JNI から直接コンストラクトされる出力クラス。
 * コンストラクタ引数の順序と型は jni_bridge.cpp の kOutputCtorSig と完全一致させること。
 * シグネチャ: "(I[F[F[FI[BII[F[F[F[FFF)V"
 */
class ProcessOutput(
    val outputType: Int,              // 0=KEYPOINTS, 1=OVERLAY_IMAGE, 2=POINT_VECTORS
    val keypointX: FloatArray,
    val keypointY: FloatArray,
    val keypointSize: FloatArray,
    val keypointCount: Int,
    val overlayPixels: ByteArray,     // CV_8UC1 グレースケール（行優先）
    val overlayWidth: Int,
    val overlayHeight: Int,
    val arrowStartX: FloatArray,
    val arrowStartY: FloatArray,
    val arrowEndX: FloatArray,
    val arrowEndY: FloatArray,
    val processingTimeMs: Float,
    // 1フレームの処理の間に、cv_lab のプロセスのすべてのスレッドが使った CPU の時間。
    // OpenCV が複数のスレッドで並列に処理すると、processingTimeMs より大きくなる。
    // 既定の値は、テストで ProcessOutput を作るときのためのもので、JNI は必ず値を渡す
    val processingCpuTimeMs: Float = 0f
)
