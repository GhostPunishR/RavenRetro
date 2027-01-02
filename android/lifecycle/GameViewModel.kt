package io.github.corvussoftware.corvusretro

import android.content.ContentResolver
import android.net.Uri
import android.view.Surface
import androidx.lifecycle.ViewModel
import androidx.lifecycle.viewModelScope
import java.io.IOException
import kotlinx.coroutines.*
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.flow.first
import kotlinx.coroutines.flow.update

internal data class GameState(
    val loading: Boolean = true,
    val paused: Boolean = false,
    val foreground: Boolean = false,
    val focus: Boolean = false,
    val error: String? = null,
) {
    val wantsAudio get() = foreground && !loading && !paused && error == null
    val playing get() = wantsAudio && focus
}

internal class GameViewModel : ViewModel() {
    private class Target(val owner: Any, val surface: Surface)
    private data class Output(val target: Target?, val run: Boolean)
    private val current = MutableStateFlow(GameState())
    val state = current.asStateFlow()
    val buttons = Buttons()
    private var worker: Job? = null
    var hasSession = false
        private set
    private var target: Target? = null
    private val output = MutableStateFlow(Output(null, false))
    private var serial = 0L

    private fun sync() {
        val active = current.value
        if (!active.playing || target == null) buttons.clear()
        output.value = Output(target.takeIf { active.foreground }, active.playing)
    }

    fun surface(owner: Any, surface: Surface?) {
        if (surface == null && owner !== target?.owner) return
        target = surface?.let { Target(owner, it) }
        sync()
    }

    fun foreground(value: Boolean) {
        current.update { it.copy(foreground = value, focus = value && it.focus) }
        sync()
    }

    fun focus(value: Boolean, lost: Boolean = false) {
        current.update { it.copy(focus = value, paused = lost || it.paused) }
        sync()
    }

    fun toggle() {
        current.update { it.copy(paused = !it.paused, focus = false) }
        sync()
    }

    fun stop() {
        serial++
        hasSession = false
        worker?.cancel()
        target = null
        current.value = GameState(foreground = current.value.foreground)
        sync()
    }

    fun open(resolver: ContentResolver, uri: Uri) {
        stop()
        val request = serial
        hasSession = true
        val previous = worker
        worker = viewModelScope.launch {
            previous?.join()
            val error = try {
                withContext(Dispatchers.IO) {
                    val id = GameHost.open(readGame(resolver, uri))
                    if (id <= 0) return@withContext failure(id.toInt())
                    try {
                        withContext(Dispatchers.Main.immediate) {
                            if (request == serial) {
                                current.update { it.copy(loading = false) }
                                sync()
                            }
                        }
                        drive(id)
                    } finally {
                        GameHost.close(id)
                    }
                }
            } catch (e: CancellationException) {
                throw e
            } catch (_: SecurityException) {
                "Accès au fichier refusé. Sélectionnez-le à nouveau."
            } catch (_: IllegalArgumentException) {
                "Taille non prise en charge. Choisissez un fichier GBC de 32 Kio à 8 Mio."
            } catch (_: IOException) {
                "Lecture impossible. Vérifiez la disponibilité du fichier."
            } catch (_: RuntimeException) {
                "Ouverture de la session impossible."
            } catch (_: LinkageError) {
                "Bibliothèque native indisponible."
            }
            if (request == serial) {
                current.update { it.copy(error = error, loading = false) }
                sync()
            }
        }
    }

    private suspend fun drive(id: Long): String {
        var bound: Output? = null
        while (true) {
            currentCoroutineContext().ensureActive()
            val next = output.value
            val surface = next.target?.surface
            if (bound != next) {
                val result = GameHost.bind(id, surface, next.run)
                if (result != 0 && next == output.value && surface?.isValid != false) return failure(result)
                bound = next
                if (result != 0) {
                    output.first { it != next }
                    continue
                }
            }
            if (!next.run || surface == null || !surface.isValid) {
                output.first { it != next }
                continue
            }
            val result = GameHost.tick(id, buttons.mask)
            if (result == -8 && (next != output.value || !surface.isValid)) {
                output.first { it != next }
            } else if (result != 0) return failure(result)
        }
    }

    override fun onCleared() { stop() }
}

private fun failure(code: Int): String = when (code) {
    -2 -> "Version du cœur incompatible."
    -3 -> "Le cœur n’a pas atteint la prochaine trame (STOP ou limite atteinte)."
    -5 -> "Cartouche refusée par CorvusCore. Choisissez un fichier GBC non compressé."
    -8 -> "Présentation Vulkan indisponible."
    -9 -> "Impossible de démarrer ou de rétablir la sortie audio."
    else -> "Erreur du cœur ($code)."
}
