package app.nanogram.messenger.core.data

import android.content.Context
import android.security.keystore.KeyGenParameterSpec
import android.security.keystore.KeyProperties
import android.util.Base64
import androidx.datastore.preferences.core.edit
import androidx.datastore.preferences.core.stringPreferencesKey
import androidx.datastore.preferences.preferencesDataStore
import kotlinx.coroutines.flow.Flow
import kotlinx.coroutines.flow.first
import kotlinx.coroutines.flow.map
import java.security.KeyStore
import javax.crypto.Cipher
import javax.crypto.KeyGenerator
import javax.crypto.SecretKey
import javax.crypto.spec.GCMParameterSpec

private val Context.sessionStore by preferencesDataStore("session")

class SessionStore(private val context: Context) {
    private val accessKey = stringPreferencesKey("access")
    private val refreshKey = stringPreferencesKey("refresh")
    private val userIdKey = stringPreferencesKey("user_id")
    private val usernameKey = stringPreferencesKey("username")
    private val displayKey = stringPreferencesKey("display")

    val signedIn: Flow<Boolean> = context.sessionStore.data.map { !it[accessKey].isNullOrBlank() }

    suspend fun accessToken(): String? = decrypt(context.sessionStore.data.first()[accessKey])
    suspend fun refreshToken(): String? = decrypt(context.sessionStore.data.first()[refreshKey])
    suspend fun userId(): String? = context.sessionStore.data.first()[userIdKey]
    suspend fun displayName(): String? = context.sessionStore.data.first()[displayKey]
    suspend fun username(): String? = context.sessionStore.data.first()[usernameKey]

    suspend fun save(access: String, refresh: String, userId: String, username: String, displayName: String) {
        context.sessionStore.edit {
            it[accessKey] = encrypt(access)
            it[refreshKey] = encrypt(refresh)
            it[userIdKey] = userId
            it[usernameKey] = username
            it[displayKey] = displayName
        }
    }

    suspend fun clear() {
        context.sessionStore.edit { it.clear() }
    }

    private fun encrypt(plain: String): String {
        val cipher = Cipher.getInstance("AES/GCM/NoPadding")
        cipher.init(Cipher.ENCRYPT_MODE, secret())
        val iv = cipher.iv
        val encrypted = cipher.doFinal(plain.toByteArray())
        return Base64.encodeToString(iv + encrypted, Base64.NO_WRAP)
    }

    private fun decrypt(blob: String?): String? {
        if (blob.isNullOrBlank()) return null
        return try {
            val raw = Base64.decode(blob, Base64.NO_WRAP)
            val iv = raw.copyOfRange(0, 12)
            val data = raw.copyOfRange(12, raw.size)
            val cipher = Cipher.getInstance("AES/GCM/NoPadding")
            cipher.init(Cipher.DECRYPT_MODE, secret(), GCMParameterSpec(128, iv))
            cipher.doFinal(data).toString(Charsets.UTF_8)
        } catch (_: Exception) {
            null
        }
    }

    private fun secret(): SecretKey {
        val store = KeyStore.getInstance("AndroidKeyStore").apply { load(null) }
        val existing = store.getKey(ALIAS, null) as? SecretKey
        if (existing != null) return existing
        val gen = KeyGenerator.getInstance(KeyProperties.KEY_ALGORITHM_AES, "AndroidKeyStore")
        gen.init(
            KeyGenParameterSpec.Builder(ALIAS, KeyProperties.PURPOSE_ENCRYPT or KeyProperties.PURPOSE_DECRYPT)
                .setBlockModes(KeyProperties.BLOCK_MODE_GCM)
                .setEncryptionPaddings(KeyProperties.ENCRYPTION_PADDING_NONE)
                .build(),
        )
        return gen.generateKey()
    }

    companion object { private const val ALIAS = "nanogram.session" }
}
