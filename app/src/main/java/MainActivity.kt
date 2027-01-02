package io.github.corvussoftware.corvusretro

import android.content.Intent
import android.os.Bundle
import android.view.MotionEvent
import androidx.activity.ComponentActivity
import androidx.activity.SystemBarStyle
import androidx.activity.compose.setContent
import androidx.activity.enableEdgeToEdge
import androidx.activity.viewModels
import androidx.compose.foundation.isSystemInDarkTheme
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.rememberCoroutineScope
import androidx.lifecycle.compose.collectAsStateWithLifecycle
import java.io.IOException
import kotlinx.coroutines.launch

class MainActivity : ComponentActivity() {
    private val game by viewModels<GameViewModel>()

    override fun dispatchGenericMotionEvent(event: MotionEvent): Boolean =
        (game.state.value.playing && game.buttons.motion(event)) || super.dispatchGenericMotionEvent(event)

    private val session by viewModels<SessionViewModel>()

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        val themes = ThemePreferences(this)
        setContent {
            val appearance by themes.appearance.collectAsStateWithLifecycle(Appearance.SYSTEM)
            val dark = when (appearance) {
                Appearance.SYSTEM -> isSystemInDarkTheme()
                Appearance.DARK -> true
                Appearance.LIGHT -> false
            }
            LaunchedEffect(dark) {
                val bars = SystemBarStyle.auto(0, 0) { dark }
                enableEdgeToEdge(bars, bars)
            }
            val scope = rememberCoroutineScope()
            CorvusRetroTheme(dark) {
                CorvusRetroNavigation(
                    session, game, appearance,
                    onTheme = { theme ->
                        scope.launch {
                            try {
                                themes.save(theme)
                            } catch (_: IOException) {
                                android.widget.Toast.makeText(
                                    this@MainActivity, "Échec de l’enregistrement du thème",
                                    android.widget.Toast.LENGTH_SHORT,
                                ).show()
                            }
                        }
                    },
                    onDiagnostics = { startActivity(Intent(this, ProbeActivity::class.java)) },
                )
            }
        }
    }

    override fun onResume() {
        super.onResume()
        game.foreground(true)
        session.setForeground(true)
    }

    override fun onPause() {
        game.foreground(false)
        session.setForeground(false)
        super.onPause()
    }
}
