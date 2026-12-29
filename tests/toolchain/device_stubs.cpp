// Bibliothèque de test Linux uniquement. Les erreurs distinctes vérifient
// l'ordre des résultats JNI sans prétendre initialiser le GPU ou l'audio.
int vulkan_probe() noexcept { return -3; }
int audio_probe() noexcept { return -899; }
