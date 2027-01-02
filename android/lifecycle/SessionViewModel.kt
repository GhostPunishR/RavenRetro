package io.github.corvussoftware.corvusretro

import android.view.Surface
import androidx.lifecycle.ViewModel
import androidx.lifecycle.viewModelScope
import java.util.concurrent.atomic.AtomicBoolean
import kotlinx.coroutines.CoroutineDispatcher
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.channels.Channel
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.launch

internal data class SessionState(
    val active: Boolean = false,
    val running: Boolean = false,
    val manuallyPaused: Boolean = false,
    val error: String? = null,
    val frame: Long = 0,
)

internal class SessionViewModel(
    dispatcher: CoroutineDispatcher = Dispatchers.Default,
) : ViewModel() {
    private enum class Action { START, STOP, TOGGLE, RESUME, SUSPEND, REDRAW }

    private val actions = Channel<Action>(Channel.UNLIMITED)
    private val current = MutableStateFlow(SessionState())
    val state = current.asStateFlow()

    // Chaque changement de taille crée une nouvelle cible, même si Android réutilise la Surface.
    // Les actions en attente ne retiennent aucune ancienne vue.
    @Volatile private var target: ((Long) -> Int)? = null
    private val redrawQueued = AtomicBoolean()

    // Seule la coroutine ci-dessous manipule le handle, y compris lors de son annulation.
    private var handle = 0L
    private var foreground = false

    init {
        viewModelScope.launch(dispatcher) {
            try {
                for (action in actions) {
                    try {
                        process(action)
                    } catch (_: LinkageError) {
                        finish("Bibliothèque native indisponible")
                    }
                }
            } finally {
                finish()
            }
        }
    }

    fun start() { actions.trySend(Action.START) }
    fun stop() { actions.trySend(Action.STOP) }
    fun togglePause() { actions.trySend(Action.TOGGLE) }

    fun setForeground(active: Boolean) {
        actions.trySend(if (active) Action.RESUME else Action.SUSPEND)
    }

    // Les notifications de SurfaceView arrivent sur le fil principal. Une ancienne
    // vue peut être détruite après l'installation de la nouvelle pendant la rotation.
    private var surfaceOwner: Any? = null

    fun setSurface(owner: Any, surface: Surface?) {
        setRenderer(owner, surface?.let { output -> { id -> SyntheticHost.render(id, output) } })
    }

    internal fun setRenderer(owner: Any = this, renderer: ((Long) -> Int)?) {
        if (renderer == null && owner !== surfaceOwner) return
        surfaceOwner = if (renderer == null) null else owner
        target = renderer
        if (!redrawQueued.getAndSet(true)) actions.trySend(Action.REDRAW)
    }

    override fun onCleared() {
        target = null
        surfaceOwner = null
        actions.cancel()
    }

    private fun process(action: Action) {
        var paused = current.value.manuallyPaused
        when (action) {
            Action.START -> {
                if (handle != 0L) return
                handle = SyntheticHost.create()
                if (handle == 0L) return finish("Création de la session impossible")
            }
            Action.STOP -> return finish()
            Action.TOGGLE -> paused = !paused
            Action.RESUME -> foreground = true
            Action.SUSPEND -> foreground = false
            Action.REDRAW -> redrawQueued.set(false)
        }
        if (handle == 0L) return

        val render = target
        val running = foreground && !paused && render != null
        if (running != current.value.running) {
            val result = SyntheticHost.setRunning(handle, running)
            if (result != 0) return finish("Transition impossible ($result)")
        }
        val observed = SyntheticHost.state(handle)
        if (observed != (if (running) 1 else 0)) {
            return finish("État natif inattendu ($observed)")
        }

        val frame = SyntheticHost.frame(handle)
        if (frame < 0) return finish("Trame indisponible")
        var error: String? = null
        if (foreground && render != null) {
            val result = render(handle)
            if (result != 0 && target === render) error = "Échec du rendu ($result)"
        }
        current.value = SessionState(true, running, paused, error, frame)
    }

    private fun finish(error: String? = null) {
        val id = handle
        handle = 0L
        val failure = if (id == 0L) null else try {
            val result = SyntheticHost.close(id)
            if (result == 0) null else "Fermeture impossible ($result)"
        } catch (_: LinkageError) {
            "Fermeture native indisponible"
        }
        current.value = SessionState(error = failure ?: error)
    }
}
