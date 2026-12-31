package com.hanzitong.cvlab.viewmodel

import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Before
import org.junit.Test

class ProcessCpuLoadMeterTest {

    private lateinit var fakeProcessCpuClock: FakeProcessCpuClock
    private lateinit var processCpuLoadMeter: ProcessCpuLoadMeter

    @Before
    fun setUp() {
        fakeProcessCpuClock = FakeProcessCpuClock()
        processCpuLoadMeter = ProcessCpuLoadMeter(fakeProcessCpuClock, measurementWindowMs = 1000L)
    }

    @Test
    fun `first sample only starts the window`() {
        assertNull(processCpuLoadMeter.sampleCpuLoadPercent())
    }

    @Test
    fun `sample before the window ends returns null`() {
        processCpuLoadMeter.sampleCpuLoadPercent()
        fakeProcessCpuClock.elapsedRealtimeMs = 999L
        fakeProcessCpuClock.processCpuTimeMs = 500L
        assertNull(processCpuLoadMeter.sampleCpuLoadPercent())
    }

    @Test
    fun `one core fully used is 100 percent`() {
        processCpuLoadMeter.sampleCpuLoadPercent()
        fakeProcessCpuClock.elapsedRealtimeMs = 1000L
        fakeProcessCpuClock.processCpuTimeMs = 1000L
        assertEquals(100f, processCpuLoadMeter.sampleCpuLoadPercent()!!, 0.01f)
    }

    @Test
    fun `threads on several cores exceed 100 percent`() {
        processCpuLoadMeter.sampleCpuLoadPercent()
        fakeProcessCpuClock.elapsedRealtimeMs = 2000L
        fakeProcessCpuClock.processCpuTimeMs = 5000L
        assertEquals(250f, processCpuLoadMeter.sampleCpuLoadPercent()!!, 0.01f)
    }

    @Test
    fun `each window measures only its own cpu time`() {
        processCpuLoadMeter.sampleCpuLoadPercent()
        fakeProcessCpuClock.elapsedRealtimeMs = 1000L
        fakeProcessCpuClock.processCpuTimeMs = 2000L
        processCpuLoadMeter.sampleCpuLoadPercent()

        fakeProcessCpuClock.elapsedRealtimeMs = 2000L
        fakeProcessCpuClock.processCpuTimeMs = 2500L
        assertEquals(50f, processCpuLoadMeter.sampleCpuLoadPercent()!!, 0.01f)
    }
}
