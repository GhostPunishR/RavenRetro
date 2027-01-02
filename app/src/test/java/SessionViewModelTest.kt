package io.github.corvussoftware.corvusretro

import androidx.lifecycle.viewModelScope
import kotlinx.coroutines.ExperimentalCoroutinesApi
import kotlinx.coroutines.cancel
import kotlinx.coroutines.test.StandardTestDispatcher
import kotlinx.coroutines.test.runCurrent
import kotlinx.coroutines.test.runTest
import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

@OptIn(ExperimentalCoroutinesApi::class)
class SessionViewModelTest {
    @Test
    fun rotationKeepsOneSessionAndRespectsManualPause() = runTest {
        val vm = SessionViewModel(StandardTestDispatcher(testScheduler))
        val ids = mutableSetOf<Long>()
        try {
            vm.setRenderer { ids += it; 0 }
            vm.start()
            runCurrent()
            assertEquals(SessionState(active = true), vm.state.value)
            vm.setForeground(true)
            vm.start()
            runCurrent()
            assertTrue(vm.state.value.running)

            vm.setForeground(false)
            vm.setRenderer(renderer = null)
            runCurrent()
            assertEquals(SessionState(active = true, frame = 1), vm.state.value)
            vm.setRenderer { ids += it; 0 }
            vm.setForeground(true)
            runCurrent()
            assertTrue(vm.state.value.running)
            vm.togglePause()
            vm.setForeground(false)
            vm.setForeground(true)
            runCurrent()
            assertEquals(SessionState(active = true, manuallyPaused = true, frame = 2), vm.state.value)
            assertEquals(0, SyntheticHost.state(ids.single()))
            vm.togglePause()
            runCurrent()
            assertEquals(1, SyntheticHost.state(ids.single()))
            vm.stop()
            vm.stop()
            runCurrent()
            assertEquals(SessionState(), vm.state.value)
            assertEquals(-1, SyntheticHost.state(ids.single()))
        } finally {
            vm.viewModelScope.cancel()
            runCurrent()
        }
    }

    @Test
    fun ignoresStaleTargetsAndClosesHostOnCancellation() = runTest {
        val vm = SessionViewModel(StandardTestDispatcher(testScheduler))
        var id = 0L
        try {
            vm.setForeground(true)
            vm.start()
            vm.setRenderer { error("Ancienne surface utilisée") }
            vm.setRenderer { id = it; -3 }
            runCurrent()
            assertTrue(id > 0)
            assertEquals("Échec du rendu (-3)", vm.state.value.error)
            vm.setRenderer { vm.setRenderer(renderer = null); -2 }
            runCurrent()
            assertNull(vm.state.value.error)
            assertEquals(0, SyntheticHost.state(id))
            assertEquals(1L, vm.state.value.frame)
            vm.setRenderer { 0 }
            runCurrent()
            assertEquals(1, SyntheticHost.state(id))
            assertEquals(2L, vm.state.value.frame)
            val replacement = Any()
            vm.setRenderer(replacement) { 0 }
            vm.setSurface(vm, null)
            runCurrent()
            assertTrue(vm.state.value.running)
            assertEquals(2L, vm.state.value.frame)
            vm.setSurface(replacement, null)
            runCurrent()
            assertEquals(SessionState(active = true, frame = 2), vm.state.value)
        } finally {
            vm.viewModelScope.cancel()
            runCurrent()
        }
        assertEquals(-1, SyntheticHost.state(id))
    }

    @Test
    fun startFailureAllowsRetry() = runTest {
        val vm = SessionViewModel(StandardTestDispatcher(testScheduler))
        try {
            val occupied = LongArray(8) { SyntheticHost.create() }
            try {
                vm.start()
                runCurrent()
                assertEquals(SessionState(error = "Création de la session impossible"), vm.state.value)
            } finally {
                occupied.forEach { SyntheticHost.close(it) }
            }
            vm.start()
            runCurrent()
            assertEquals(SessionState(active = true), vm.state.value)
        } finally {
            vm.viewModelScope.cancel()
            runCurrent()
        }
    }
}
