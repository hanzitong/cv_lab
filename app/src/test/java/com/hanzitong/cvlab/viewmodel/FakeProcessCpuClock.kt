package com.hanzitong.cvlab.viewmodel

/**
 * ユニットテストで、プロセスの CPU の時間と経った時間を、テストが決めた値にするための偽物。
 * JVM の上では android.os.Process を呼べないので、AndroidProcessCpuClock の代わりに使う。
 */
class FakeProcessCpuClock : ProcessCpuClock {
    var processCpuTimeMs: Long = 0L
    var elapsedRealtimeMs: Long = 0L

    override fun readProcessCpuTimeMs(): Long = processCpuTimeMs

    override fun readElapsedRealtimeMs(): Long = elapsedRealtimeMs
}
