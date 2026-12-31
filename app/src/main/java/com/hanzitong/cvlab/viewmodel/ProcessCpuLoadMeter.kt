package com.hanzitong.cvlab.viewmodel

import android.os.Process
import android.os.SystemClock

/**
 * cv_lab のプロセスが使った CPU の時間と、経った時間を読む。
 * ユニットテスト（JVM の上）は Android の API を呼べないので、テストでは偽物に差し替える（DD-11 と同じ考え方）。
 */
interface ProcessCpuClock {
    /** このプロセスのすべてのスレッドが、プロセスの起動からこれまでに使った CPU の時間 [ms] */
    fun readProcessCpuTimeMs(): Long

    /** 端末の起動から経った時間 [ms]。端末が眠っている間も進む */
    fun readElapsedRealtimeMs(): Long
}

object AndroidProcessCpuClock : ProcessCpuClock {
    override fun readProcessCpuTimeMs(): Long = Process.getElapsedCpuTime()

    override fun readElapsedRealtimeMs(): Long = SystemClock.elapsedRealtime()
}

/**
 * cv_lab のプロセスの CPU の使用率を、1つのコアを 100% として求める（`top` と同じ基準）。
 * 複数のスレッドが別々のコアで同時に動くと、100% を超える（Pixel 7a の8つのコアを使い切ると 800%）。
 *
 * 1フレームの CPU の時間（ProcessOutput.processingCpuTimeMs）は、そのフレームの処理だけの負荷を表す。
 * この使用率は、フレームの処理に加えて、カメラ、描画など、プロセス全体の負荷を表す。
 *
 * MainViewModel.onFrameResult（CameraX の解析のスレッド）だけが呼ぶので、ロックは取らない。
 */
class ProcessCpuLoadMeter(
    private val processCpuClock: ProcessCpuClock,
    private val measurementWindowMs: Long = 1000L
) {
    private var windowStartCpuTimeMs: Long = 0L
    private var windowStartRealtimeMs: Long = 0L
    private var windowHasStarted: Boolean = false

    /**
     * 測る区間の長さが measurementWindowMs を過ぎていたら、その区間の使用率 [%] を返し、次の区間を始める。
     * 過ぎていなければ null を返す。最初の呼び出しは、区間を始めるだけで null を返す。
     */
    fun sampleCpuLoadPercent(): Float? {
        val currentCpuTimeMs = processCpuClock.readProcessCpuTimeMs()
        val currentRealtimeMs = processCpuClock.readElapsedRealtimeMs()
        if (!windowHasStarted) {
            windowStartCpuTimeMs = currentCpuTimeMs
            windowStartRealtimeMs = currentRealtimeMs
            windowHasStarted = true
            return null
        }

        val windowLengthMs = currentRealtimeMs - windowStartRealtimeMs
        if (windowLengthMs < measurementWindowMs) return null

        val cpuLoadPercent = (currentCpuTimeMs - windowStartCpuTimeMs) * 100f / windowLengthMs
        windowStartCpuTimeMs = currentCpuTimeMs
        windowStartRealtimeMs = currentRealtimeMs
        return cpuLoadPercent
    }
}
