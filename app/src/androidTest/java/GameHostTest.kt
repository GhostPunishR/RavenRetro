package io.github.corvussoftware.corvusretro

import org.junit.Assert.*
import org.junit.Assume.assumeTrue
import org.junit.Test

class GameHostTest {
    @Test
    fun rejectsInvalidCartridgesAndStaleSessions() {
        assumeTrue(BuildConfig.HAS_CGB)
        val data = ByteArray(32768)
        assertEquals(-5L, GameHost.open(data))
        // Cartouche de test CGB sans mapper, instructions NOP. Aucun fichier externe.
        data[0x143] = 0x80.toByte()
        for (i in 0x134..0x14c) data[0x14d] = (data[0x14d] - data[i] - 1).toByte()
        val id = GameHost.open(data)
        assertTrue(id > 0)
        try {
            assertEquals(-4L, GameHost.open(data))
            assertEquals(0, GameHost.bind(id, null, false))
            assertEquals(-4, GameHost.tick(id, 0))
        } finally {
            GameHost.close(id)
        }
        assertEquals(-4, GameHost.bind(id, null, false))
        GameHost.close(id)
    }
}
