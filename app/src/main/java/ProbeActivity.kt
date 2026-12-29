package io.github.ghostpunishr.ravenretro

import android.app.Activity
import android.os.Bundle
import android.util.Log
import android.view.Gravity
import android.widget.TextView
import kotlin.concurrent.thread

class ProbeActivity : Activity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        val output = TextView(this).apply {
            gravity = Gravity.CENTER
            textSize = 20f
            setText(R.string.checking)
        }
        setContentView(output)
        thread(name = "RavenProbe") {
            val result = try {
                report(NativeBridge.probe())
            } catch (_: LinkageError) {
                getString(R.string.jni_error)
            }
            Log.i("RavenProbe", result)
            runOnUiThread {
                if (!isDestroyed && !isFinishing) output.text = result
            }
        }
    }
}
