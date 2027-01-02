package io.github.corvussoftware.corvusretro

import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Test

class SyntheticHostTest {
    @Test
    fun lifecycleAndStaleHandles() {
        val host = SyntheticHost
        assertEquals(-1, host.state(0))
        assertEquals(-1, host.close(-1))
        val id = host.create()
        assertTrue(id > 0)
        try {
            assertEquals(0, host.state(id))
            assertEquals(0L, host.frame(id))
            repeat(300) {
                assertEquals(0, host.setRunning(id, true))
                assertEquals(0, host.setRunning(id, true))
                assertEquals(1, host.state(id))
                assertEquals(0, host.setRunning(id, false))
                assertEquals(0, host.state(id))
                assertEquals(it + 1L, host.frame(id))
            }
        } finally {
            assertEquals(0, host.close(id))
        }
        val next = host.create()
        try {
            assertTrue(next > 0 && next != id)
            assertEquals(-1, host.state(id))
            assertEquals(-1L, host.frame(id))
            assertEquals(0L, host.frame(next))
            assertEquals(-1, host.setRunning(id, true))
            assertEquals(-1, host.close(id))
            assertEquals(0, host.state(next))
        } finally {
            assertEquals(0, host.close(next))
        }
    }

    @Test
    fun sessionsAreIndependentAndCapacityIsRecovered() {
        val host = SyntheticHost
        val ids = LongArray(8) { host.create() }
        try {
            assertTrue(ids.all { it > 0 })
            assertEquals(8, ids.toSet().size)
            assertEquals(0L, host.create())
            assertEquals(0, host.setRunning(ids.first(), true))
            assertEquals(0, host.state(ids.last()))
            assertEquals(0, host.close(ids.last()))
            ids[ids.lastIndex] = host.create()
            assertTrue(ids.last() > 0)
            assertEquals(1, host.state(ids.first()))
        } finally {
            ids.forEach { assertEquals(0, host.close(it)) }
        }
    }
}
