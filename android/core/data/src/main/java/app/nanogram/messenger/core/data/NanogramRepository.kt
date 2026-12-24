package app.nanogram.messenger.core.data

import android.content.Context
import android.net.ConnectivityManager
import android.net.NetworkCapabilities
import app.nanogram.messenger.core.database.MetaEntity
import app.nanogram.messenger.core.database.NanogramDatabase
import app.nanogram.messenger.core.database.OutboxEntity
import app.nanogram.messenger.core.model.Chat
import app.nanogram.messenger.core.model.Folder
import app.nanogram.messenger.core.model.Message
import app.nanogram.messenger.core.model.SessionInfo
import app.nanogram.messenger.core.model.User
import app.nanogram.messenger.core.network.ApiException
import app.nanogram.messenger.core.network.NanogramApi
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.flow.Flow
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.map
import kotlinx.coroutines.withContext
import java.security.MessageDigest
import java.util.UUID

class NanogramRepository(
    private val context: Context,
    private val db: NanogramDatabase,
    private val api: NanogramApi,
    private val session: SessionStore,
) {
    val chats: Flow<List<Chat>> = db.chats().observe().map { rows -> rows.map { it.toModel() } }
    val signedIn: Flow<Boolean> = session.signedIn
    private val _online = MutableStateFlow(true)
    val online: StateFlow<Boolean> = _online
    private val _connection = MutableStateFlow("connected")
    val connection: StateFlow<String> = _connection

    fun messages(chatId: String): Flow<List<Message>> =
        db.messages().observe(chatId).map { rows -> rows.map { it.toModel() } }

    fun chat(chatId: String): Flow<Chat?> = db.chats().observeOne(chatId).map { it?.toModel() }

    suspend fun currentUser(): User? {
        val id = session.userId() ?: return null
        return db.users().get(id)?.toModel() ?: User(
            id,
            session.username().orEmpty(),
            session.displayName().orEmpty(),
        )
    }

    suspend fun register(username: String, displayName: String, password: String) = withContext(Dispatchers.IO) {
        val result = api.register(username, displayName, password, deviceName())
        session.save(result.access, result.refresh, result.user.id, result.user.username, result.user.displayName)
        db.users().upsert(result.user.toEntity())
        refreshAll()
    }

    suspend fun login(username: String, password: String) = withContext(Dispatchers.IO) {
        val result = api.login(username, password, deviceName())
        session.save(result.access, result.refresh, result.user.id, result.user.username, result.user.displayName)
        db.users().upsert(result.user.toEntity())
        refreshAll()
    }

    suspend fun logout() = withContext(Dispatchers.IO) {
        token()?.let { runCatching { api.logout(it) } }
        session.clear()
        db.chats().clear(); db.messages().clear(); db.users().clear(); db.outbox().clear(); db.meta().clear()
    }

    suspend fun refreshAll() = withContext(Dispatchers.IO) {
        val token = token() ?: return@withContext
        _online.value = hasNetwork()
        if (!_online.value) {
            _connection.value = "offline"
            return@withContext
        }
        try {
            val chats = api.listChats(token)
            db.chats().upsert(chats.map { it.toEntity() })
            var after = db.meta().get("pts")?.toLongOrNull() ?: 0L
            var pages = 0
            while (pages < 10) {
                val pts = api.sync(token, after)
                if (pts == after) break
                after = pts
                db.meta().put(MetaEntity("pts", pts.toString()))
                pages++
            }
            drainOutbox()
            _connection.value = "connected"
        } catch (e: ApiException) {
            if (e.code == "unauthorized") refreshTokens()
            _connection.value = "error"
        } catch (_: Exception) {
            _connection.value = "offline"
            _online.value = false
        }
    }

    suspend fun openChat(chatId: String) = withContext(Dispatchers.IO) {
        val token = token() ?: return@withContext
        val (page, _) = api.messages(token, chatId)
        db.messages().upsert(page.map { it.toEntity() })
        val last = page.maxOfOrNull { it.seq } ?: 0L
        if (last > 0) runCatching { api.read(token, chatId, last) }
        refreshAll()
    }

    suspend fun loadOlder(chatId: String, beforeSeq: Long) = withContext(Dispatchers.IO) {
        val token = token() ?: return@withContext
        val (page, _) = api.messages(token, chatId, beforeSeq)
        db.messages().upsert(page.map { it.toEntity() })
    }

    suspend fun sendText(chatId: String, text: String, replyTo: String = "") = withContext(Dispatchers.IO) {
        val me = currentUser() ?: return@withContext
        val clientId = UUID.randomUUID().toString()
        val now = System.currentTimeMillis()
        val pending = Message(
            id = clientId,
            chatId = chatId,
            seq = Long.MAX_VALUE - now,
            senderId = me.id,
            senderName = me.displayName,
            clientMsgId = clientId,
            type = "text",
            text = text,
            replyTo = replyTo,
            createdAt = now,
            state = "pending",
        )
        db.messages().upsert(pending.toEntity())
        db.outbox().upsert(OutboxEntity(clientId, chatId, text, "text", replyTo, "", now, 0, "pending"))
        db.chats().get(chatId)?.let {
            db.chats().upsert(it.copy(lastText = text, lastAt = now, draft = ""))
        }
        drainOutbox()
    }

    suspend fun retry(clientMsgId: String) = withContext(Dispatchers.IO) {
        db.outbox().mark(clientMsgId, "pending")
        db.messages().setState(clientMsgId, "pending")
        drainOutbox()
    }

    suspend fun deleteLocal(clientMsgId: String) = withContext(Dispatchers.IO) {
        db.outbox().delete(clientMsgId)
        db.messages().deleteByClientId(clientMsgId)
    }

    suspend fun drainOutbox() = withContext(Dispatchers.IO) {
        val token = token() ?: return@withContext
        for (item in db.outbox().pending()) {
            try {
                val sent = api.send(token, item.chatId, item.clientMsgId, item.text, item.type, item.replyTo, item.mediaId)
                db.messages().deleteByClientId(item.clientMsgId)
                db.messages().upsert(sent.toEntity())
                db.outbox().delete(item.clientMsgId)
            } catch (_: Exception) {
                db.outbox().mark(item.clientMsgId, "failed")
                db.messages().setState(item.clientMsgId, "failed")
            }
        }
    }

    suspend fun searchUsers(q: String): List<User> = withContext(Dispatchers.IO) {
        val token = token() ?: return@withContext emptyList()
        api.searchUsers(token, q)
    }

    suspend fun startDirect(peerId: String): Chat = withContext(Dispatchers.IO) {
        val token = token() ?: error("signed out")
        val chat = api.createDirect(token, peerId)
        db.chats().upsert(chat.toEntity())
        chat
    }

    suspend fun createGroup(title: String, type: String, members: List<String>): Chat = withContext(Dispatchers.IO) {
        val token = token() ?: error("signed out")
        val chat = api.createGroup(token, title, type, members)
        db.chats().upsert(chat.toEntity())
        chat
    }

    suspend fun setDraft(chatId: String, draft: String) = withContext(Dispatchers.IO) {
        db.chats().setDraft(chatId, draft)
        token()?.let { runCatching { api.updateChat(it, chatId, draft = draft) } }
    }

    suspend fun updateChat(chatId: String, archived: Boolean? = null, muted: Boolean? = null, pinned: Boolean? = null) =
        withContext(Dispatchers.IO) {
            val token = token() ?: return@withContext
            api.updateChat(token, chatId, archived, muted, pinned)
            refreshAll()
        }

    suspend fun edit(chatId: String, messageId: String, text: String) = withContext(Dispatchers.IO) {
        val token = token() ?: return@withContext
        db.messages().upsert(api.edit(token, chatId, messageId, text).toEntity())
    }

    suspend fun deleteMessage(chatId: String, messageId: String, forEveryone: Boolean) = withContext(Dispatchers.IO) {
        val token = token() ?: return@withContext
        api.delete(token, chatId, messageId, forEveryone)
        openChat(chatId)
    }

    suspend fun react(chatId: String, messageId: String, emoji: String) = withContext(Dispatchers.IO) {
        token()?.let { api.react(it, chatId, messageId, emoji) }
        openChat(chatId)
    }

    suspend fun pin(chatId: String, messageId: String) = withContext(Dispatchers.IO) {
        token()?.let { api.pin(it, chatId, messageId) }
        openChat(chatId)
    }

    suspend fun forward(chatId: String, messageId: String, toChatId: String) = withContext(Dispatchers.IO) {
        val token = token() ?: return@withContext
        api.forward(token, chatId, messageId, toChatId, UUID.randomUUID().toString())
        refreshAll()
    }

    suspend fun search(q: String): Pair<List<Chat>, List<Message>> = withContext(Dispatchers.IO) {
        val token = token() ?: return@withContext emptyList<Chat>() to emptyList()
        api.search(token, q)
    }

    suspend fun folders(): List<Folder> = withContext(Dispatchers.IO) {
        token()?.let { api.folders(it) } ?: emptyList()
    }

    suspend fun saveFolder(title: String, chatIds: List<String>) = withContext(Dispatchers.IO) {
        token()?.let { api.upsertFolder(it, title, chatIds) }
    }

    suspend fun members(chatId: String) = withContext(Dispatchers.IO) {
        token()?.let { api.members(it, chatId) } ?: emptyList()
    }

    suspend fun leave(chatId: String) = withContext(Dispatchers.IO) {
        token()?.let { api.leave(it, chatId) }
        refreshAll()
    }

    suspend fun sessions(): List<SessionInfo> = withContext(Dispatchers.IO) {
        token()?.let { api.sessions(it) } ?: emptyList()
    }

    suspend fun revokeSession(id: String) = withContext(Dispatchers.IO) {
        token()?.let { api.revokeSession(it, id) }
    }

    suspend fun updateProfile(name: String, bio: String, lastSeen: String) = withContext(Dispatchers.IO) {
        val token = token() ?: return@withContext
        val user = api.updateMe(token, name, bio, lastSeen)
        db.users().upsert(user.toEntity())
        session.save(token, session.refreshToken().orEmpty(), user.id, user.username, user.displayName)
    }

    suspend fun privacy() = withContext(Dispatchers.IO) { token()?.let { api.privacy(it) } ?: ("contacts" to "contacts") }

    suspend fun updatePrivacy(lastSeen: String, invites: String) = withContext(Dispatchers.IO) {
        token()?.let { api.updatePrivacy(it, lastSeen, invites) }
    }

    suspend fun blocks() = withContext(Dispatchers.IO) { token()?.let { api.blocks(it) } ?: emptyList() }

    suspend fun block(userId: String) = withContext(Dispatchers.IO) { token()?.let { api.block(it, userId) } }
    suspend fun report(userId: String, reason: String) = withContext(Dispatchers.IO) {
        token()?.let { api.report(it, userId, reason) }
    }

    suspend fun deleteAccount() = withContext(Dispatchers.IO) {
        token()?.let { api.deleteAccount(it) }
        logout()
    }

    suspend fun typing(chatId: String, typing: Boolean) = withContext(Dispatchers.IO) {
        token()?.let { runCatching { api.typing(it, chatId, typing) } }
    }

    suspend fun sendMedia(chatId: String, bytes: ByteArray, mime: String, type: String, caption: String, width: Int, height: Int, durationMs: Int) =
        withContext(Dispatchers.IO) {
            val token = token() ?: return@withContext
            val sha = MessageDigest.getInstance("SHA-256").digest(bytes).joinToString("") { "%02x".format(it) }
            val (mediaId, chunk, present) = api.beginMedia(token, mime, bytes.size.toLong(), sha, width, height, durationMs)
            if (!present) {
                var offset = 0
                var index = 0
                while (offset < bytes.size) {
                    val end = minOf(offset + chunk, bytes.size)
                    api.uploadChunk(token, mediaId, index, bytes.copyOfRange(offset, end))
                    offset = end
                    index++
                }
                api.finishMedia(token, mediaId)
            }
            val clientId = UUID.randomUUID().toString()
            val sent = api.send(token, chatId, clientId, caption, type, mediaId = mediaId)
            db.messages().upsert(sent.toEntity())
            refreshAll()
        }

    suspend fun downloadMedia(mediaId: String): ByteArray = withContext(Dispatchers.IO) {
        val token = token() ?: return@withContext ByteArray(0)
        api.downloadMedia(token, mediaId)
    }

    suspend fun pollOnce() = withContext(Dispatchers.IO) {
        val token = token() ?: return@withContext
        runCatching { api.poll(token) }
        refreshAll()
        val chats = db.chats().observe()
        // refresh visible chat pages lazily via openChat from UI
        chats
    }

    private suspend fun refreshTokens() {
        val refresh = session.refreshToken() ?: return
        val result = api.refresh(refresh)
        session.save(result.access, result.refresh, result.user.id, result.user.username, result.user.displayName)
    }

    private suspend fun token(): String? = session.accessToken()

    private fun deviceName(): String = android.os.Build.MODEL.ifBlank { "Android" }

    private fun hasNetwork(): Boolean {
        val cm = context.getSystemService(ConnectivityManager::class.java)
        val network = cm.activeNetwork ?: return false
        val caps = cm.getNetworkCapabilities(network) ?: return false
        return caps.hasCapability(NetworkCapabilities.NET_CAPABILITY_INTERNET)
    }
}
