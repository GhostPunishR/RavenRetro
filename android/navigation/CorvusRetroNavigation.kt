package io.github.corvussoftware.corvusretro

import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.ui.platform.LocalContext
import androidx.compose.foundation.layout.*
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Surface
import androidx.compose.material3.adaptive.currentWindowAdaptiveInfo
import androidx.compose.runtime.*
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp
import androidx.lifecycle.compose.collectAsStateWithLifecycle
import androidx.navigation3.runtime.NavEntry
import androidx.navigation3.ui.NavDisplay

internal enum class Page { HOME, SESSION, SETTINGS, GAME }

@Composable
internal fun CorvusRetroNavigation(
    session: SessionViewModel,
    game: GameViewModel,
    appearance: Appearance,
    onTheme: (Appearance) -> Unit,
    onDiagnostics: () -> Unit,
) {
    var page by rememberSaveable { mutableStateOf(Page.HOME) }
    val resolver = LocalContext.current.applicationContext.contentResolver
    val picker = rememberLauncherForActivityResult(ActivityResultContracts.OpenDocument()) { uri ->
        if (uri != null) {
            game.open(resolver, uri)
            page = Page.GAME
        }
    }
    val select = { picker.launch(arrayOf("*/*")) }
    val stack = if (page == Page.HOME) listOf(Page.HOME) else listOf(Page.HOME, page)
    val wide = currentWindowAdaptiveInfo().windowSizeClass.isWidthAtLeastBreakpoint(600)
    val home = {
        if (page == Page.SESSION) session.stop()
        if (page == Page.GAME) game.stop()
        page = Page.HOME
    }
    // Après recréation de l'activité, start conserve la session du ViewModel si elle existe.
    LaunchedEffect(page) {
        if (page == Page.GAME && !game.hasSession) page = Page.HOME
        if (page == Page.SESSION) session.start()
    }
    Surface(
        color = MaterialTheme.colorScheme.background, contentColor = MaterialTheme.colorScheme.onBackground,
        modifier = Modifier.fillMaxSize(),
    ) {
        Box(Modifier.safeDrawingPadding(), contentAlignment = Alignment.TopCenter) {
            NavDisplay(
                backStack = stack, onBack = home,
                modifier = Modifier.widthIn(max = 1080.dp).fillMaxSize(),
            ) { entry ->
                NavEntry(entry) {
                    when (entry) {
                        Page.HOME -> HomeScreen(
                            wide, select, { page = Page.SESSION }, { page = Page.SETTINGS }, onDiagnostics,
                        )
                        Page.GAME -> {
                            val state by game.state.collectAsStateWithLifecycle()
                            GameAudioFocus(game, state.wantsAudio)
                            GameScreen(state, game.buttons, game::surface, game::toggle, select, home)
                        }
                        Page.SETTINGS -> SettingsScreen(appearance, onTheme, home)
                        Page.SESSION -> {
                            val state by session.state.collectAsStateWithLifecycle()
                            SessionScreen(
                                wide, state, session::setSurface, session::togglePause,
                                session::start, home,
                            )
                        }
                    }
                }
            }
        }
    }
}
