package app.nanogram.messenger.core.data

import android.content.Context
import androidx.datastore.preferences.core.booleanPreferencesKey
import androidx.datastore.preferences.core.edit
import androidx.datastore.preferences.core.stringPreferencesKey
import androidx.datastore.preferences.preferencesDataStore
import kotlinx.coroutines.flow.Flow
import kotlinx.coroutines.flow.map

private val Context.prefsStore by preferencesDataStore("prefs")

class PrefsStore(private val context: Context) {
    private val themeKey = stringPreferencesKey("theme")
    private val wallpaperKey = booleanPreferencesKey("wallpaper")
    private val pureBlackKey = booleanPreferencesKey("pure_black")
    private val languageKey = stringPreferencesKey("language")

    val theme: Flow<String> = context.prefsStore.data.map { it[themeKey] ?: "system" }
    val wallpaper: Flow<Boolean> = context.prefsStore.data.map { it[wallpaperKey] ?: true }
    val pureBlack: Flow<Boolean> = context.prefsStore.data.map { it[pureBlackKey] ?: false }
    val language: Flow<String> = context.prefsStore.data.map { it[languageKey] ?: "en" }

    suspend fun setTheme(value: String) {
        context.prefsStore.edit { it[themeKey] = value }
    }

    suspend fun setWallpaper(value: Boolean) {
        context.prefsStore.edit { it[wallpaperKey] = value }
    }

    suspend fun setPureBlack(value: Boolean) {
        context.prefsStore.edit { it[pureBlackKey] = value }
    }

    suspend fun setLanguage(value: String) {
        context.prefsStore.edit { it[languageKey] = value }
    }
}
