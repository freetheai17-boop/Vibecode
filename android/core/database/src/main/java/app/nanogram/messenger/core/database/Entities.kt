package app.nanogram.messenger.core.database

import androidx.room.Entity
import androidx.room.Index
import androidx.room.PrimaryKey

@Entity(tableName = "chats")
data class ChatEntity(
    @PrimaryKey val id: String,
    val type: String,
    val title: String,
    val lastSeq: Long,
    val lastReadSeq: Long,
    val unread: Int,
    val muted: Boolean,
    val archived: Boolean,
    val pinned: Boolean,
    val peerId: String,
    val lastText: String,
    val lastAt: Long,
    val lastSenderName: String,
    val memberCount: Int,
    val draft: String,
    val role: String,
)

@Entity(
    tableName = "messages",
    indices = [Index("chatId"), Index(value = ["senderId", "clientMsgId"], unique = true)],
)
data class MessageEntity(
    @PrimaryKey val id: String,
    val chatId: String,
    val seq: Long,
    val senderId: String,
    val senderName: String,
    val clientMsgId: String,
    val type: String,
    val text: String,
    val replyTo: String,
    val createdAt: Long,
    val editedAt: Long,
    val deletedAt: Long,
    val mediaId: String,
    val mediaMime: String,
    val state: String,
    val pinned: Boolean,
)

@Entity(tableName = "users")
data class UserEntity(
    @PrimaryKey val id: String,
    val username: String,
    val displayName: String,
    val bio: String,
    val lastSeenAt: Long,
    val online: Boolean,
)

@Entity(tableName = "outbox")
data class OutboxEntity(
    @PrimaryKey val clientMsgId: String,
    val chatId: String,
    val text: String,
    val type: String,
    val replyTo: String,
    val mediaId: String,
    val createdAt: Long,
    val attempts: Int,
    val state: String,
)

@Entity(tableName = "meta")
data class MetaEntity(
    @PrimaryKey val key: String,
    val value: String,
)
