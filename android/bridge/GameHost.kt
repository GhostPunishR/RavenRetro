package io.github.corvussoftware.corvusretro

import android.view.Surface

internal object GameHost {
    init { System.loadLibrary("corvusretro") }

    @Synchronized external fun open(rom: ByteArray): Long
    @Synchronized external fun bind(id: Long, surface: Surface?, running: Boolean): Int
    @Synchronized external fun tick(id: Long, buttons: Int): Int
    @Synchronized external fun close(id: Long)
}
