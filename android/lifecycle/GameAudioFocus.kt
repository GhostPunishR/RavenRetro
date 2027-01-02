package io.github.corvussoftware.corvusretro

import android.media.AudioAttributes
import android.media.AudioFocusRequest
import android.media.AudioManager
import androidx.compose.runtime.Composable
import androidx.compose.runtime.DisposableEffect
import androidx.compose.ui.platform.LocalContext

@Composable
internal fun GameAudioFocus(game: GameViewModel, enabled: Boolean) {
    val context = LocalContext.current
    DisposableEffect(game, enabled, context) {
        val audio = context.getSystemService(AudioManager::class.java)
        var alive = true
        val request = AudioFocusRequest.Builder(AudioManager.AUDIOFOCUS_GAIN)
            .setAudioAttributes(AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_GAME).build())
            .setWillPauseWhenDucked(true)
            .setOnAudioFocusChangeListener { change ->
                if (alive) game.focus(change == AudioManager.AUDIOFOCUS_GAIN, change == AudioManager.AUDIOFOCUS_LOSS)
            }.build()
        if (enabled) {
            val granted = audio?.requestAudioFocus(request) == AudioManager.AUDIOFOCUS_REQUEST_GRANTED
            game.focus(granted, !granted)
        }
        onDispose {
            alive = false
            if (enabled) {
                audio?.abandonAudioFocusRequest(request)
                game.focus(false)
            }
        }
    }
}
