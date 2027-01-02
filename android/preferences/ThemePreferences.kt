package io.github.corvussoftware.corvusretro

import android.content.Context
import androidx.datastore.preferences.core.edit
import androidx.datastore.preferences.core.stringPreferencesKey
import androidx.datastore.preferences.preferencesDataStore
import java.io.IOException
import kotlinx.coroutines.flow.catch
import kotlinx.coroutines.flow.map

internal enum class Appearance(val title: String) {
    SYSTEM("Système"), LIGHT("Clair"), DARK("Sombre");

    companion object {
        fun from(value: String?) = entries.firstOrNull { it.name == value } ?: SYSTEM
    }
}

private val Context.settings by preferencesDataStore("settings")
private val key = stringPreferencesKey("appearance")

internal class ThemePreferences(context: Context) {
    private val store = context.applicationContext.settings
    val appearance = store.data.map { Appearance.from(it[key]) }.catch {
        if (it !is IOException) throw it
        emit(Appearance.SYSTEM)
    }

    suspend fun save(theme: Appearance) {
        store.edit { it[key] = theme.name }
    }
}
