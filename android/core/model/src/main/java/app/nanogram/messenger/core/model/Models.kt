package app.nanogram.messenger.core.model

data class User(
    val id: String,
    val username: String,
    val displayName: String,
    val bio: String = "",
    val lastSeenAt: Long = 0,
    val online: Boolean = false,
)

data class Chat(
    val id: String,
    val type: String,
    val title: String,
    val lastSeq: Long = 0,
    val lastReadSeq: Long = 0,
    val unread: Int = 0,
    val muted: Boolean = false,
    val archived: Boolean = false,
    val pinned: Boolean = false,
    val peerId: String = "",
    val lastText: String = "",
    val lastAt: Long = 0,
    val lastSenderName: String = "",
    val memberCount: Int = 0,
    val draft: String = "",
    val role: String = "member",
)

data class Message(
    val id: String,
    val chatId: String,
    val seq: Long,
    val senderId: String,
    val senderName: String,
    val clientMsgId: String,
    val type: String,
    val text: String,
    val replyTo: String = "",
    val createdAt: Long,
    val editedAt: Long = 0,
    val deletedAt: Long = 0,
    val mediaId: String = "",
    val mediaMime: String = "",
    val state: String = "sent",
    val pinned: Boolean = false,
    val reactions: List<Pair<String, String>> = emptyList(),
)

data class SessionInfo(
    val id: String,
    val deviceName: String,
    val lastSeenAt: Long,
    val current: Boolean,
)

data class Folder(
    val id: String,
    val title: String,
    val chatIds: List<String>,
)

enum class MessageState { Pending, Sent, Read, Failed }
