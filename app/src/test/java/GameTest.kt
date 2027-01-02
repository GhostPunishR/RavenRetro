package io.github.corvussoftware.corvusretro

import java.io.ByteArrayInputStream
import java.io.IOException
import java.io.InputStream
import kotlinx.coroutines.test.runTest
import org.junit.Assert.*
import org.junit.Test

class GameTest {
    @Test
    fun boundedDocuments() = runTest {
        val valid = ByteArray(32768) { it.toByte() }
        assertArrayEquals(valid, readCartridge(ByteArrayInputStream(valid)))
        for (size in listOf(0, 32767, 8388609)) {
            val result = runCatching { readCartridge(ByteArrayInputStream(ByteArray(size))) }
            assertTrue(result.exceptionOrNull() is IllegalArgumentException)
        }
        val broken = object : InputStream() {
            override fun read(): Int = throw IOException()
        }
        assertTrue(runCatching { readCartridge(broken) }.exceptionOrNull() is IOException)
    }

    @Test
    fun directionsAndChords() {
        assertEquals(0, directions(.2f, -.3f))
        assertEquals(5, directions(1f, -1f))
        assertEquals(10, directions(-1f, 1f))
        val buttons = Buttons()
        buttons.touch(1, true)
        buttons.touch(16, true)
        assertEquals(17, buttons.mask)
        buttons.touch(1, false)
        assertEquals(16, buttons.mask)
        buttons.clear()
        assertEquals(0, buttons.mask)
    }

    @Test
    fun playbackRequiresForegroundAndAudio() {
        val active = GameState(loading = false, focus = true, foreground = true)
        assertTrue(active.playing)
        assertFalse(active.copy(foreground = false).playing)
        assertFalse(active.copy(paused = true).playing)
        assertFalse(active.copy(focus = false).playing)
        assertFalse(active.copy(error = "Erreur").wantsAudio)
        assertFalse(active.copy(loading = true).wantsAudio)
    }
}
