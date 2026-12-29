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
}
