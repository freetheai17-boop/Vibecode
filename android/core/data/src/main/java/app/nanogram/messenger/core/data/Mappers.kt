package app.nanogram.messenger.core.data

import app.nanogram.messenger.core.database.ChatEntity
import app.nanogram.messenger.core.database.MessageEntity
import app.nanogram.messenger.core.database.UserEntity
import app.nanogram.messenger.core.model.Chat
import app.nanogram.messenger.core.model.Message
import app.nanogram.messenger.core.model.User

fun Chat.toEntity() = ChatEntity(
    id, type, title, lastSeq, lastReadSeq, unread, muted, archived, pinned, peerId,
    lastText, lastAt, lastSenderName, memberCount, draft, role,
)

fun ChatEntity.toModel() = Chat(
    id, type, title, lastSeq, lastReadSeq, unread, muted, archived, pinned, peerId,
    lastText, lastAt, lastSenderName, memberCount, draft, role,
)

fun Message.toEntity() = MessageEntity(
    id.ifBlank { clientMsgId }, chatId, seq, senderId, senderName, clientMsgId, type, text,
    replyTo, createdAt, editedAt, deletedAt, mediaId, mediaMime, state, pinned,
)

fun MessageEntity.toModel() = Message(
    id, chatId, seq, senderId, senderName, clientMsgId, type, text, replyTo, createdAt,
    editedAt, deletedAt, mediaId, mediaMime, state, pinned,
)

fun User.toEntity() = UserEntity(id, username, displayName, bio, lastSeenAt, online)
fun UserEntity.toModel() = User(id, username, displayName, bio, lastSeenAt, online)
