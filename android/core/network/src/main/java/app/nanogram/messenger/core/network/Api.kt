package app.nanogram.messenger.core.network

import app.nanogram.messenger.core.model.Chat
import app.nanogram.messenger.core.model.Folder
import app.nanogram.messenger.core.model.Message
import app.nanogram.messenger.core.model.SessionInfo
import app.nanogram.messenger.core.model.User
import okhttp3.MediaType.Companion.toMediaType
import okhttp3.OkHttpClient
import okhttp3.Request
import okhttp3.RequestBody.Companion.toRequestBody
import java.util.concurrent.TimeUnit

class ApiException(val code: String, override val message: String) : Exception(message)

class NanogramApi(
    private val baseUrl: String = BuildConfig.BASE_URL,
    private val client: OkHttpClient = OkHttpClient.Builder()
        .connectTimeout(15, TimeUnit.SECONDS)
        .readTimeout(30, TimeUnit.SECONDS)
        .build(),
) {
    private val proto = "application/x-protobuf".toMediaType()

    fun register(username: String, displayName: String, password: String, device: String): AuthResult {
        val w = ProtoWriter()
        w.string(1, username); w.string(2, displayName); w.string(3, password); w.string(5, device)
        return parseAuth(post("/v1/auth/register", w.toByteArray(), null))
    }

    fun login(username: String, password: String, device: String): AuthResult {
        val w = ProtoWriter()
        w.string(1, username); w.string(2, password); w.string(3, device)
        return parseAuth(post("/v1/auth/login", w.toByteArray(), null))
    }

    fun refresh(refreshToken: String): AuthResult {
        val w = ProtoWriter(); w.string(1, refreshToken)
        return parseAuth(post("/v1/auth/refresh", w.toByteArray(), null))
    }

    fun me(token: String) = parseUser(get("/v1/users/me", token))

    fun searchUsers(token: String, q: String): List<User> {
        val bytes = get("/v1/users/search?q=${java.net.URLEncoder.encode(q, "UTF-8")}", token)
        return ProtoReader(bytes).fields().filter { it.number == 1 }.map { parseUser(it.bytes) }.toList()
    }

    fun listChats(token: String): List<Chat> {
        val bytes = get("/v1/chats", token)
        return ProtoReader(bytes).fields().filter { it.number == 1 }.map { parseChat(it.bytes) }.toList()
    }

    fun createDirect(token: String, peerId: String): Chat {
        val w = ProtoWriter(); w.string(1, "direct"); w.string(4, peerId)
        return parseChat(post("/v1/chats", w.toByteArray(), token))
    }

    fun createGroup(token: String, title: String, type: String, members: List<String>): Chat {
        val w = ProtoWriter(); w.string(1, type); w.string(2, title)
        members.forEach { w.string(3, it) }
        return parseChat(post("/v1/chats", w.toByteArray(), token))
    }

    fun messages(token: String, chatId: String, beforeSeq: Long? = null): Pair<List<Message>, Boolean> {
        val q = if (beforeSeq != null) "?before_seq=$beforeSeq" else ""
        val bytes = get("/v1/chats/$chatId/messages$q", token)
        val fields = ProtoReader(bytes).fields().toList()
        val msgs = fields.filter { it.number == 1 }.map { parseMessage(it.bytes) }
        val more = fields.firstOrNull { it.number == 2 }?.varint == 1L
        return msgs to more
    }

    fun send(token: String, chatId: String, clientMsgId: String, text: String, type: String = "text", replyTo: String = "", mediaId: String = ""): Message {
        val w = ProtoWriter()
        w.string(1, clientMsgId); w.string(2, type); w.string(3, text); w.string(4, replyTo); w.string(5, mediaId)
        return parseMessage(post("/v1/chats/$chatId/messages", w.toByteArray(), token))
    }

    fun edit(token: String, chatId: String, messageId: String, text: String): Message {
        val w = ProtoWriter(); w.string(1, text)
        return parseMessage(patch("/v1/chats/$chatId/messages/$messageId", w.toByteArray(), token))
    }

    fun delete(token: String, chatId: String, messageId: String, forEveryone: Boolean) {
        val w = ProtoWriter(); w.bool(1, forEveryone)
        deleteReq("/v1/chats/$chatId/messages/$messageId", w.toByteArray(), token)
    }

    fun react(token: String, chatId: String, messageId: String, emoji: String) {
        val w = ProtoWriter(); w.string(1, emoji)
        post("/v1/chats/$chatId/messages/$messageId/react", w.toByteArray(), token)
    }

    fun read(token: String, chatId: String, seq: Long) {
        val w = ProtoWriter(); w.int64(1, seq)
        post("/v1/chats/$chatId/read", w.toByteArray(), token)
    }

    fun typing(token: String, chatId: String, typing: Boolean) {
        val w = ProtoWriter(); w.bool(1, typing)
        post("/v1/chats/$chatId/typing", w.toByteArray(), token)
    }

    fun sync(token: String, after: Long): Long {
        val bytes = get("/v1/sync?after=$after", token)
        return ProtoReader(bytes).fields().firstOrNull { it.number == 1 }?.varint ?: after
    }

    fun search(token: String, q: String): Pair<List<Chat>, List<Message>> {
        val bytes = get("/v1/search?q=${java.net.URLEncoder.encode(q, "UTF-8")}", token)
        val fields = ProtoReader(bytes).fields().toList()
        return fields.filter { it.number == 1 }.map { parseChat(it.bytes) } to
            fields.filter { it.number == 2 }.map { parseMessage(it.bytes) }
    }

    fun sessions(token: String): List<SessionInfo> {
        val bytes = get("/v1/auth/sessions", token)
        return ProtoReader(bytes).fields().filter { it.number == 1 }.map { f ->
            var id = ""; var name = ""; var seen = 0L; var current = false
            f.nested().fields().forEach {
                when (it.number) {
                    1 -> id = it.str(); 2 -> name = it.str(); 4 -> seen = it.varint; 5 -> current = it.varint == 1L
                }
            }
            SessionInfo(id, name, seen, current)
        }.toList()
    }

    fun folders(token: String): List<Folder> {
        val bytes = get("/v1/folders", token)
        return ProtoReader(bytes).fields().filter { it.number == 1 }.map { f ->
            var id = ""; var title = ""; val ids = mutableListOf<String>()
            f.nested().fields().forEach {
                when (it.number) { 1 -> id = it.str(); 2 -> title = it.str(); 3 -> ids += it.str() }
            }
            Folder(id, title, ids)
        }.toList()
    }

    fun updateChat(token: String, chatId: String, archived: Boolean? = null, muted: Boolean? = null, pinned: Boolean? = null, draft: String? = null) {
        val w = ProtoWriter()
        if (muted != null) w.boolPresent(2, muted)
        if (archived != null) w.boolPresent(3, archived)
        if (pinned != null) w.boolPresent(4, pinned)
        if (draft != null) w.stringPresent(6, draft)
        patch("/v1/chats/$chatId", w.toByteArray(), token)
    }

    fun logout(token: String) { post("/v1/auth/logout", ByteArray(0), token) }

    fun poll(token: String): String {
        val bytes = get("/v1/live/poll?timeout_ms=20000", token)
        return ProtoReader(bytes).fields().firstOrNull { it.number == 1 }?.str() ?: "idle"
    }

    fun pin(token: String, chatId: String, messageId: String) {
        post("/v1/chats/$chatId/messages/$messageId/pin", ByteArray(0), token)
    }

    fun forward(token: String, chatId: String, messageId: String, toChatId: String, clientMsgId: String): Message {
        val w = ProtoWriter(); w.string(1, toChatId); w.string(2, clientMsgId)
        return parseMessage(post("/v1/chats/$chatId/messages/$messageId/forward", w.toByteArray(), token))
    }

    fun members(token: String, chatId: String): List<Pair<User, String>> {
        val bytes = get("/v1/chats/$chatId/members", token)
        return ProtoReader(bytes).fields().filter { it.number == 1 }.map { f ->
            var user = User("", "", ""); var role = "member"
            f.nested().fields().forEach {
                when (it.number) { 1 -> user = parseUser(it.bytes); 2 -> role = it.str() }
            }
            user to role
        }.toList()
    }

    fun leave(token: String, chatId: String) { post("/v1/chats/$chatId/leave", ByteArray(0), token) }

    fun updateMe(token: String, displayName: String, bio: String, lastSeen: String): User {
        val w = ProtoWriter(); w.string(1, displayName); w.string(2, bio); w.string(3, lastSeen)
        return parseUser(patch("/v1/users/me", w.toByteArray(), token))
    }

    fun block(token: String, userId: String) { post("/v1/users/$userId/block", ByteArray(0), token) }
    fun unblock(token: String, userId: String) { deleteReq("/v1/users/$userId/block", ByteArray(0), token) }
    fun report(token: String, userId: String, reason: String) {
        val w = ProtoWriter(); w.string(1, reason)
        post("/v1/users/$userId/report", w.toByteArray(), token)
    }
    fun blocks(token: String): List<User> {
        val bytes = get("/v1/blocks", token)
        return ProtoReader(bytes).fields().filter { it.number == 1 }.map { parseUser(it.bytes) }.toList()
    }
    fun privacy(token: String): Pair<String, String> {
        val bytes = get("/v1/privacy", token)
        var last = "contacts"; var invites = "contacts"
        ProtoReader(bytes).fields().forEach {
            if (it.number == 1) last = it.str(); if (it.number == 2) invites = it.str()
        }
        return last to invites
    }
    fun updatePrivacy(token: String, lastSeen: String, invites: String) {
        val w = ProtoWriter(); w.string(1, lastSeen); w.string(2, invites)
        patch("/v1/privacy", w.toByteArray(), token)
    }
    fun deleteAccount(token: String) { deleteReq("/v1/users/me", ByteArray(0), token) }
    fun revokeSession(token: String, id: String) { deleteReq("/v1/auth/sessions/$id", ByteArray(0), token) }
    fun upsertFolder(token: String, title: String, chatIds: List<String>): List<Folder> {
        val w = ProtoWriter(); w.string(2, title); chatIds.forEach { w.string(3, it) }
        post("/v1/folders", w.toByteArray(), token)
        return folders(token)
    }

    fun beginMedia(token: String, mime: String, size: Long, sha256: String, width: Int, height: Int, durationMs: Int): Triple<String, Int, Boolean> {
        val w = ProtoWriter()
        w.string(1, mime); w.int64(2, size); w.string(3, sha256)
        w.int32(4, width); w.int32(5, height); w.int32(6, durationMs)
        val bytes = post("/v1/media/begin", w.toByteArray(), token)
        var id = ""; var chunk = 512 * 1024; var present = false
        ProtoReader(bytes).fields().forEach {
            when (it.number) { 1 -> id = it.str(); 2 -> chunk = it.varint.toInt(); 3 -> present = it.varint == 1L }
        }
        return Triple(id, chunk, present)
    }

    fun uploadChunk(token: String, mediaId: String, index: Int, bytes: ByteArray) {
        call(
            Request.Builder().url("$baseUrl/v1/media/$mediaId/chunk/$index")
                .put(bytes.toRequestBody("application/octet-stream".toMediaType()))
                .header("Authorization", "Bearer $token").build()
        )
    }

    fun finishMedia(token: String, mediaId: String) {
        val w = ProtoWriter(); w.string(1, mediaId)
        post("/v1/media/$mediaId/finish", w.toByteArray(), token)
    }

    fun downloadMedia(token: String, mediaId: String): ByteArray = get("/v1/media/$mediaId", token)

    fun mediaUrl(mediaId: String) = "$baseUrl/v1/media/$mediaId"

    private fun get(path: String, token: String?): ByteArray = call(
        Request.Builder().url(baseUrl + path).get().apply { token?.let { header("Authorization", "Bearer $it") } }.build()
    )

    private fun post(path: String, body: ByteArray, token: String?): ByteArray = call(
        Request.Builder().url(baseUrl + path).post(body.toRequestBody(proto)).apply { token?.let { header("Authorization", "Bearer $it") } }.build()
    )

    private fun patch(path: String, body: ByteArray, token: String?): ByteArray = call(
        Request.Builder().url(baseUrl + path).patch(body.toRequestBody(proto)).apply { token?.let { header("Authorization", "Bearer $it") } }.build()
    )

    private fun deleteReq(path: String, body: ByteArray, token: String?): ByteArray = call(
        Request.Builder().url(baseUrl + path).delete(body.toRequestBody(proto)).apply { token?.let { header("Authorization", "Bearer $it") } }.build()
    )

    private fun call(request: Request): ByteArray {
        client.newCall(request).execute().use { res ->
            val bytes = res.body?.bytes() ?: ByteArray(0)
            if (!res.isSuccessful) {
                var code = "internal"; var message = "Something went wrong."
                ProtoReader(bytes).fields().forEach {
                    if (it.number == 1) code = it.str()
                    if (it.number == 2) message = it.str()
                }
                throw ApiException(code, message)
            }
            return bytes
        }
    }
}

data class AuthResult(val access: String, val refresh: String, val user: User)

private fun parseAuth(bytes: ByteArray): AuthResult {
    var access = ""; var refresh = ""; var user = User("", "", "")
    ProtoReader(bytes).fields().forEach {
        when (it.number) {
            1 -> access = it.str(); 2 -> refresh = it.str(); 4 -> user = parseUser(it.bytes)
        }
    }
    return AuthResult(access, refresh, user)
}

fun parseUser(bytes: ByteArray): User {
    var id = ""; var username = ""; var name = ""; var bio = ""; var seen = 0L; var online = false
    ProtoReader(bytes).fields().forEach {
        when (it.number) {
            1 -> id = it.str(); 2 -> username = it.str(); 3 -> name = it.str(); 4 -> bio = it.str()
            5 -> seen = it.varint; 6 -> online = it.varint == 1L
        }
    }
    return User(id, username, name, bio, seen, online)
}

fun parseChat(bytes: ByteArray): Chat {
    var id = ""; var type = ""; var title = ""; var lastSeq = 0L; var lastRead = 0L; var unread = 0
    var muted = false; var archived = false; var pinned = false; var peer = ""; var lastText = ""
    var lastAt = 0L; var lastSender = ""; var members = 0; var draft = ""; var role = "member"
    ProtoReader(bytes).fields().forEach {
        when (it.number) {
            1 -> id = it.str(); 2 -> type = it.str(); 3 -> title = it.str()
            5 -> lastSeq = it.varint; 6 -> lastRead = it.varint; 7 -> unread = it.varint.toInt()
            8 -> muted = it.varint == 1L; 9 -> archived = it.varint == 1L; 10 -> pinned = it.varint == 1L
            11 -> peer = it.str(); 12 -> lastText = it.str(); 13 -> lastAt = it.varint
            14 -> lastSender = it.str(); 15 -> members = it.varint.toInt(); 16 -> draft = it.str(); 17 -> role = it.str()
        }
    }
    return Chat(id, type, title, lastSeq, lastRead, unread, muted, archived, pinned, peer, lastText, lastAt, lastSender, members, draft, role)
}

fun parseMessage(bytes: ByteArray): Message {
    var id = ""; var chatId = ""; var seq = 0L; var sender = ""; var senderName = ""; var client = ""
    var type = "text"; var text = ""; var reply = ""; var created = 0L; var edited = 0L; var deleted = 0L
    var mediaId = ""; var mime = ""; var state = "sent"; var pinned = false
    ProtoReader(bytes).fields().forEach {
        when (it.number) {
            1 -> id = it.str(); 2 -> chatId = it.str(); 3 -> seq = it.varint; 4 -> sender = it.str()
            5 -> senderName = it.str(); 6 -> client = it.str(); 7 -> type = it.str(); 8 -> text = it.str()
            9 -> reply = it.str(); 11 -> created = it.varint; 12 -> edited = it.varint; 13 -> deleted = it.varint
            15 -> it.nested().fields().forEach { m -> if (m.number == 1) mediaId = m.str(); if (m.number == 2) mime = m.str() }
            16 -> pinned = it.varint == 1L; 17 -> state = it.str()
        }
    }
    return Message(id, chatId, seq, sender, senderName, client, type, text, reply, created, edited, deleted, mediaId, mime, state, pinned)
}
