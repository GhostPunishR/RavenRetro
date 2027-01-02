package io.github.corvussoftware.corvusretro

import android.content.ContentResolver
import android.net.Uri
import java.io.ByteArrayOutputStream
import java.io.IOException
import java.io.InputStream
import kotlinx.coroutines.currentCoroutineContext
import kotlinx.coroutines.ensureActive

internal suspend fun readGame(resolver: ContentResolver, uri: Uri): ByteArray {
    if (uri.scheme != ContentResolver.SCHEME_CONTENT) throw IOException()
    return resolver.openInputStream(uri)?.use { readCartridge(it) } ?: throw IOException()
}

// Les fournisseurs SAF peuvent renvoyer un flux sans taille connue.
internal suspend fun readCartridge(input: InputStream): ByteArray {
    val result = ByteArrayOutputStream()
    val chunk = ByteArray(32768)
    while (true) {
        currentCoroutineContext().ensureActive()
        val n = input.read(chunk)
        if (n < 0) break
        if (n == 0) throw IOException()
        require(result.size() + n <= 8 * 1024 * 1024)
        result.write(chunk, 0, n)
    }
    require(result.size() >= 32768)
    return result.toByteArray()
}
