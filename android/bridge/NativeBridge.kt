package io.github.corvussoftware.corvusretro

internal object NativeBridge {
    init {
        System.loadLibrary("corvusretro")
    }

    // Une rotation peut relancer l’activité pendant la sonde audio précédente.
    @Synchronized
    external fun probe(): IntArray
}

internal fun report(codes: IntArray): String {
    val labels = listOf("JNI / C++ / Rust", "Vulkan", "AAudio")
    if (codes.size != labels.size) return "Réponse JNI invalide"
    return labels.zip(codes.asIterable()).joinToString("\n") { (label, code) ->
        if (code == 0) "$label OK" else "$label erreur $code"
    }
}
