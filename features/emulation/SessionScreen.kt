package io.github.corvussoftware.corvusretro

import android.view.Surface
import android.view.SurfaceHolder
import android.view.SurfaceView
import androidx.compose.foundation.background
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.*
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.res.painterResource
import androidx.compose.ui.semantics.*
import androidx.compose.ui.unit.dp
import androidx.compose.ui.viewinterop.AndroidView

@Composable
internal fun SessionScreen(
    wide: Boolean,
    state: SessionState,
    onSurface: (Any, Surface?) -> Unit,
    togglePause: () -> Unit,
    retry: () -> Unit,
    close: () -> Unit,
) {
    Column(
        Modifier.fillMaxSize().verticalScroll(rememberScrollState()).padding(16.dp),
        verticalArrangement = Arrangement.spacedBy(18.dp),
    ) {
        PageTitle("Horizon violet", close)
        if (wide) {
            Row(horizontalArrangement = Arrangement.spacedBy(20.dp)) {
                Box(Modifier.weight(1.75f)) { NativeOutput(onSurface) }
                Box(Modifier.weight(1f)) { Controls(state, togglePause, retry, close) }
            }
        } else {
            NativeOutput(onSurface)
            Controls(state, togglePause, retry, close)
        }
    }
}

@Composable
private fun NativeOutput(onSurface: (Any, Surface?) -> Unit) {
    AndroidView(
        modifier = Modifier.fillMaxWidth().aspectRatio(16f / 9).background(Color.Black)
            .semantics { contentDescription = "Scène de test native, lac au coucher du soleil" },
        factory = { context ->
            SurfaceView(context).apply {
                val owner = Any()
                holder.addCallback(object : SurfaceHolder.Callback {
                    override fun surfaceCreated(holder: SurfaceHolder) = Unit

                    override fun surfaceChanged(holder: SurfaceHolder, format: Int, width: Int, height: Int) {
                        onSurface(owner, holder.surface)
                    }

                    override fun surfaceDestroyed(holder: SurfaceHolder) = onSurface(owner, null)
                })
            }
        },
    )
}

@Composable
private fun Controls(state: SessionState, toggle: () -> Unit, retry: () -> Unit, close: () -> Unit) {
    val status = when {
        state.error != null -> state.error
        !state.active -> "Ouverture…"
        state.running -> "Session active"
        else -> "En pause"
    }
    Column(verticalArrangement = Arrangement.spacedBy(12.dp)) {
        Text(
            status, Modifier.semantics { liveRegion = LiveRegionMode.Polite },
            color = if (state.error == null) MaterialTheme.colorScheme.primary else MaterialTheme.colorScheme.error,
            style = MaterialTheme.typography.titleLarge,
        )
        if (BuildConfig.DEBUG && state.active) {
            Text(
                "Cœur de test · Trame ${state.frame}",
                style = MaterialTheme.typography.labelLarge,
                color = MaterialTheme.colorScheme.onSurface,
            )
        }
        Text(
            "Scène fixe de contrôle. Les reflets changent à chaque reprise.",
            color = MaterialTheme.colorScheme.onSurfaceVariant,
        )
        if (!state.active && state.error != null) {
            ActionButton("Réessayer", R.drawable.ic_play, retry)
        } else if (state.manuallyPaused) {
            ActionButton("Reprendre", R.drawable.ic_play, toggle)
        } else {
            ActionButton("Pause", R.drawable.ic_pause, toggle, enabled = state.running)
        }
        OutlinedButton(
            onClick = close, modifier = Modifier.fillMaxWidth().heightIn(min = 52.dp),
            shape = MaterialTheme.shapes.large,
        ) {
            Icon(painterResource(R.drawable.ic_stop), null, Modifier.size(18.dp))
            Spacer(Modifier.width(10.dp))
            Text("Terminer")
        }
    }
}
