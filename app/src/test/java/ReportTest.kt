package io.github.corvussoftware.corvusretro

import org.junit.Assert.assertEquals
import org.junit.Test

class ReportTest {
    @Test
    fun rejectsIncompleteResult() {
        assertEquals("Réponse JNI invalide", report(intArrayOf(0, 0)))
    }

    @Test
    fun keepsNativeErrorsSeparate() {
        assertEquals("JNI / C++ / Rust OK\nVulkan erreur -3\nAAudio erreur -8", report(intArrayOf(0, -3, -8)))
    }
}
