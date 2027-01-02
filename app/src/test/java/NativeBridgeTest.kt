package io.github.corvussoftware.corvusretro

import org.junit.Assert.assertArrayEquals
import org.junit.Test

class NativeBridgeTest {
    @Test
    fun roundTripsRustCallbackAndPreservesDeviceErrors() {
        val codes = NativeBridge.probe()
        assertArrayEquals(intArrayOf(0, -3, -899), codes)
    }
}
