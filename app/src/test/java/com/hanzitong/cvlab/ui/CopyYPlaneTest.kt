package com.hanzitong.cvlab.ui

import org.junit.Assert.assertArrayEquals
import org.junit.Assert.assertEquals
import org.junit.Test
import java.nio.ByteBuffer

class CopyYPlaneTest {

    private val expected = byteArrayOf(1, 2, 3, 4, 5, 6)

    @Test
    fun `no padding is copied as is`() {
        val buffer = ByteBuffer.wrap(byteArrayOf(1, 2, 3, 4, 5, 6))
        assertArrayEquals(expected, copyYPlane(buffer, rowStride = 3, width = 3, height = 2))
    }

    @Test
    fun `row padding is removed`() {
        val buffer = ByteBuffer.wrap(byteArrayOf(1, 2, 3, 0, 0, 4, 5, 6, 0, 0))
        assertArrayEquals(expected, copyYPlane(buffer, rowStride = 5, width = 3, height = 2))
    }

    @Test
    fun `last row without padding does not underflow`() {
        val buffer = ByteBuffer.wrap(byteArrayOf(1, 2, 3, 0, 0, 4, 5, 6))
        assertArrayEquals(expected, copyYPlane(buffer, rowStride = 5, width = 3, height = 2))
    }

    @Test
    fun `source buffer position is not changed`() {
        val buffer = ByteBuffer.wrap(byteArrayOf(1, 2, 3, 0, 0, 4, 5, 6))
        copyYPlane(buffer, rowStride = 5, width = 3, height = 2)
        assertEquals(0, buffer.position())
    }
}
