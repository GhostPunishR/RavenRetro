package io.github.corvussoftware.corvusretro

import android.view.InputDevice
import android.view.KeyEvent
import android.view.MotionEvent

internal class Buttons {
    @Volatile var mask = 0
        private set
    private var touch = 0
    private var keys = 0
    private var axes = 0

    private fun update() { mask = touch or keys or axes }

    fun clear() {
        touch = 0
        keys = 0
        axes = 0
        update()
    }

    fun touch(bit: Int, down: Boolean) {
        touch = if (down) touch or bit else touch and bit.inv()
        update()
    }

    fun key(event: KeyEvent): Boolean {
        val bit = when (event.keyCode) {
            KeyEvent.KEYCODE_DPAD_RIGHT -> 1
            KeyEvent.KEYCODE_DPAD_LEFT -> 2
            KeyEvent.KEYCODE_DPAD_UP -> 4
            KeyEvent.KEYCODE_DPAD_DOWN -> 8
            KeyEvent.KEYCODE_BUTTON_A -> 16
            KeyEvent.KEYCODE_BUTTON_B -> 32
            KeyEvent.KEYCODE_BUTTON_SELECT -> 64
            KeyEvent.KEYCODE_BUTTON_START -> 128
            else -> return false
        }
        keys = when (event.action) {
            KeyEvent.ACTION_DOWN -> keys or bit
            KeyEvent.ACTION_UP -> keys and bit.inv()
            else -> return false
        }
        update()
        return true
    }

    fun motion(event: MotionEvent): Boolean {
        if (!event.isFromSource(InputDevice.SOURCE_JOYSTICK) || event.action != MotionEvent.ACTION_MOVE) return false
        fun axis(hat: Int, stick: Int): Float =
            event.getAxisValue(hat).takeIf { it != 0f } ?: event.getAxisValue(stick)
        axes = directions(
            axis(MotionEvent.AXIS_HAT_X, MotionEvent.AXIS_X),
            axis(MotionEvent.AXIS_HAT_Y, MotionEvent.AXIS_Y),
        )
        update()
        return true
    }
}

internal fun directions(x: Float, y: Float): Int =
    (if (x > .5f) 1 else if (x < -.5f) 2 else 0) or
        (if (y < -.5f) 4 else if (y > .5f) 8 else 0)
