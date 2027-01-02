package io.github.corvussoftware.corvusretro

import android.app.Activity
import android.content.ClipData
import android.content.ClipboardManager
import android.os.Build
import android.os.Bundle
import android.util.Log
import android.widget.Button
import android.widget.TextView
import android.widget.Toast
import kotlin.concurrent.thread

class ProbeActivity : Activity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContentView(R.layout.probe)
        val device = getString(
            R.string.device_info, Build.MANUFACTURER, Build.MODEL,
            Build.VERSION.RELEASE, Build.VERSION.SDK_INT, Build.SUPPORTED_ABIS.first(),
        )
        findViewById<TextView>(R.id.device).text = device
        thread(name = "CorvusRetroProbe") {
            val result = try {
                report(NativeBridge.probe())
            } catch (_: LinkageError) {
                getString(R.string.jni_error)
            }
            runOnUiThread {
                if (isDestroyed || isFinishing) return@runOnUiThread
                // Garder les trois lignes attendues par check-device.sh sans données du téléphone.
                Log.i("CorvusRetroProbe", result)
                findViewById<TextView>(R.id.results).text = result
                findViewById<Button>(R.id.copy).apply {
                    isEnabled = true
                    setOnClickListener { copyReport(device, result) }
                }
            }
        }
    }

    private fun copyReport(device: String, result: String) {
        val label = getString(R.string.app_name)
        val text = "$label ${BuildConfig.VERSION_NAME}\n$device\n$result"
        getSystemService(ClipboardManager::class.java)
            ?.setPrimaryClip(ClipData.newPlainText(label, text)) ?: return
        if (Build.VERSION.SDK_INT < 33) {
            Toast.makeText(this, R.string.copied, Toast.LENGTH_SHORT).show()
        }
    }
}
