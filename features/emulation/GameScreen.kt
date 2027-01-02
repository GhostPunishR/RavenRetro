package io.github.corvussoftware.corvusretro

import android.view.Surface
import android.view.SurfaceHolder
import android.view.SurfaceView
import androidx.compose.foundation.background
import androidx.compose.foundation.focusable
import androidx.compose.foundation.gestures.awaitEachGesture
import androidx.compose.foundation.gestures.awaitFirstDown
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.focus.FocusRequester
import androidx.compose.ui.focus.focusRequester
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.input.key.onPreviewKeyEvent
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.semantics.*
import androidx.compose.ui.unit.dp
import androidx.compose.ui.viewinterop.AndroidView

@Composable
internal fun GameScreen(
    state: GameState, buttons: Buttons, onSurface: (Any, Surface?) -> Unit,
    toggle: () -> Unit, select: () -> Unit, close: () -> Unit,
) {
    val padFocus = remember { FocusRequester() }
    LaunchedEffect(state.playing) {
        if (state.playing) padFocus.requestFocus()
    }
    BoxWithConstraints(
        Modifier.fillMaxSize().padding(12.dp)
            .onPreviewKeyEvent { state.playing && buttons.key(it.nativeKeyEvent) }
            .focusRequester(padFocus).focusable(),
    ) {
        if (state.error != null || state.loading) {
            Column(Modifier.verticalScroll(rememberScrollState()), verticalArrangement = Arrangement.spacedBy(16.dp)) {
                PageTitle("Game Boy Color", close)
                Text(state.error ?: "Chargement de la cartouche…")
                if (state.error != null) ActionButton("Choisir un autre fichier", R.drawable.ic_play, select)
            }
        } else if (maxWidth > maxHeight) {
            Row(Modifier.fillMaxSize(), verticalAlignment = Alignment.CenterVertically) {
                Box(Modifier.weight(1f), contentAlignment = Alignment.Center) { Display(onSurface) }
                ControlsPanel(Modifier.width(minOf(350.dp, this@BoxWithConstraints.maxWidth * .48f)), state, buttons, toggle, close)
            }
        } else {
            Column(Modifier.fillMaxSize(), horizontalAlignment = Alignment.CenterHorizontally) {
                Box(Modifier.weight(1f), contentAlignment = Alignment.Center) { Display(onSurface) }
                ControlsPanel(Modifier.heightIn(max = this@BoxWithConstraints.maxHeight * .55f).widthIn(max = 440.dp), state, buttons, toggle, close)
            }
        }
    }
}

@Composable
private fun Display(output: (Any, Surface?) -> Unit) {
    AndroidView(
        modifier = Modifier.aspectRatio(160f / 144).background(Color.Black)
            .semantics { contentDescription = "Écran Game Boy Color" },
        factory = { context ->
            SurfaceView(context).apply {
                keepScreenOn = true
                val token = Any()
                holder.addCallback(object : SurfaceHolder.Callback {
                    override fun surfaceCreated(holder: SurfaceHolder) = Unit
                    override fun surfaceChanged(holder: SurfaceHolder, format: Int, width: Int, height: Int) {
                        output(token, holder.surface)
                    }
                    override fun surfaceDestroyed(holder: SurfaceHolder) = output(token, null)
                })
            }
        },
    )
}

@Composable
private fun ControlsPanel(
    modifier: Modifier, state: GameState, buttons: Buttons, toggle: () -> Unit, close: () -> Unit,
) {
    Column(modifier.verticalScroll(rememberScrollState()).padding(6.dp),
        horizontalAlignment = Alignment.CenterHorizontally, verticalArrangement = Arrangement.spacedBy(6.dp)) {
        val label = when {
            state.paused -> "En pause"
            !state.focus -> "Audio suspendu"
            else -> "160 × 144  ·  48 kHz"
        }
        Text("CorvusCore  ·  $label", style = MaterialTheme.typography.labelLarge)
        Row(Modifier.fillMaxWidth(), verticalAlignment = Alignment.CenterVertically,
            horizontalArrangement = Arrangement.SpaceBetween) {
            Column(horizontalAlignment = Alignment.CenterHorizontally) {
                Pad("↑", 4, buttons, state.playing)
                Row {
                    Pad("←", 2, buttons, state.playing)
                    Spacer(Modifier.size(40.dp))
                    Pad("→", 1, buttons, state.playing)
                }
                Pad("↓", 8, buttons, state.playing)
            }
            Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                Box(Modifier.padding(top = 24.dp)) { Pad("B", 32, buttons, state.playing) }
                Pad("A", 16, buttons, state.playing)
            }
        }
        Row(horizontalArrangement = Arrangement.spacedBy(16.dp)) {
            Pad("Select", 64, buttons, state.playing)
            Pad("Start", 128, buttons, state.playing)
        }
        Row(horizontalArrangement = Arrangement.spacedBy(12.dp)) {
            Button(onClick = toggle) { Text(if (state.paused) "Reprendre" else "Pause") }
            OutlinedButton(onClick = close) { Text("Terminer") }
        }
    }
}

@Composable
private fun Pad(label: String, bit: Int, buttons: Buttons, enabled: Boolean) {
    var down by remember(enabled) { mutableStateOf(false) }
    val colors = MaterialTheme.colorScheme
    val color = when {
        down -> colors.tertiaryContainer
        bit == 16 || bit == 32 -> colors.primary
        else -> colors.secondaryContainer
    }
    Surface(
        color = color, shape = CircleShape,
        modifier = Modifier.size(if (bit >= 64) 88.dp else 48.dp, 48.dp)
            .semantics { role = Role.Button; if (!enabled) disabled() }
            .pointerInput(enabled, buttons, bit) {
                if (!enabled) return@pointerInput
                awaitEachGesture {
                    val first = awaitFirstDown(requireUnconsumed = false)
                    first.consume()
                    down = true
                    buttons.touch(bit, true)
                    try {
                        do {
                            val event = awaitPointerEvent()
                            val finger = event.changes.find { it.id == first.id } ?: break
                            finger.consume()
                        } while (finger.pressed)
                    } finally {
                        down = false
                        buttons.touch(bit, false)
                    }
                }
            },
    ) { Box(contentAlignment = Alignment.Center) { Text(label, style = MaterialTheme.typography.titleMedium) } }
}
