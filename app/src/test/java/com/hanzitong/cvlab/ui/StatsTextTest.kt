package com.hanzitong.cvlab.ui

import org.junit.Assert.assertEquals
import org.junit.Test

class StatsTextTest {

    @Test
    fun `KEYPOINTS shows keypoint count`() {
        assertEquals("Keypoints: 12  |  8 ms", statsText(0, keypointCount = 12, vectorCount = 0, timeMs = 8.6f))
    }

    @Test
    fun `OVERLAY_IMAGE shows only processing time`() {
        assertEquals("8 ms", statsText(1, keypointCount = 0, vectorCount = 0, timeMs = 8.6f))
    }

    @Test
    fun `POINT_VECTORS shows vector count`() {
        assertEquals("Vectors: 5  |  8 ms", statsText(2, keypointCount = 0, vectorCount = 5, timeMs = 8.6f))
    }

    @Test
    fun `cpu stats show cpu time per frame and process load`() {
        assertEquals(
            "CPU 312 ms/frame  |  process 290% (1 core = 100%)",
            cpuStatsText(processingCpuTimeMs = 312.7f, processCpuLoadPercent = 290.4f)
        )
    }

    @Test
    fun `cpu stats show dashes before the process load is known`() {
        assertEquals(
            "CPU 0 ms/frame  |  process -- (1 core = 100%)",
            cpuStatsText(processingCpuTimeMs = 0f, processCpuLoadPercent = null)
        )
    }
}
