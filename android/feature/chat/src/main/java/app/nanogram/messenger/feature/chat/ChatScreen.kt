package app.nanogram.messenger.feature.chat

import androidx.compose.foundation.background
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.imePadding
import androidx.compose.foundation.layout.navigationBarsPadding
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.statusBarsPadding
import androidx.compose.foundation.layout.widthIn
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.itemsIndexed
import androidx.compose.foundation.lazy.rememberLazyListState
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.automirrored.filled.ArrowBack
import androidx.compose.material.icons.filled.MoreVert
import androidx.compose.material3.DropdownMenu
import androidx.compose.material3.DropdownMenuItem
import androidx.compose.material3.ExperimentalMaterial3Api
import androidx.compose.material3.Icon
import androidx.compose.material3.IconButton
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.ModalBottomSheet
import androidx.compose.material3.Text
import androidx.compose.material3.rememberModalBottomSheetState
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.platform.LocalClipboardManager
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.text.AnnotatedString
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import app.nanogram.messenger.core.designsystem.Avatar
import app.nanogram.messenger.core.designsystem.SegmentedItem
import app.nanogram.messenger.core.designsystem.bubbleShape
import app.nanogram.messenger.core.model.Chat
import app.nanogram.messenger.core.model.Message
import app.nanogram.messenger.feature.compose.ComposerBar
import java.text.SimpleDateFormat
import java.util.Date
import java.util.Locale

@OptIn(ExperimentalMaterial3Api::class)
@Composable
fun ChatScreen(
    chat: Chat?,
    messages: List<Message>,
    myId: String,
    draft: String,
    reply: Message?,
    editing: Message?,
    recording: Boolean,
    recordSeconds: Int,
    onBack: () -> Unit,
    onInfo: () -> Unit,
    onDraft: (String) -> Unit,
    onSend: () -> Unit,
    onAttach: () -> Unit,
    onMic: () -> Unit,
    onReply: (Message) -> Unit,
    onEdit: (Message) -> Unit,
    onCancelReply: () -> Unit,
    onReact: (Message, String) -> Unit,
    onPin: (Message) -> Unit,
    onDelete: (Message, Boolean) -> Unit,
    onForward: (Message) -> Unit,
    onRetry: (Message) -> Unit,
    onOpenPhoto: (Message) -> Unit,
    onMute: () -> Unit,
    onArchive: () -> Unit,
) {
    var menu by remember { mutableStateOf(false) }
    var action by remember { mutableStateOf<Message?>(null) }
    val list = rememberLazyListState()
    val clipboard = LocalClipboardManager.current
    LaunchedEffect(messages.size) {
        if (messages.isNotEmpty()) list.animateScrollToItem(messages.lastIndex)
    }
    Column(Modifier.fillMaxSize().statusBarsPadding().navigationBarsPadding().imePadding()) {
        Row(
            Modifier.fillMaxWidth().background(MaterialTheme.colorScheme.surfaceContainer).padding(horizontal = 4.dp, vertical = 4.dp),
            verticalAlignment = Alignment.CenterVertically,
        ) {
            IconButton(onClick = onBack) { Icon(Icons.AutoMirrored.Filled.ArrowBack, contentDescription = stringResource(R.string.back)) }
            Avatar(chat?.title ?: "", chat?.peerId ?: chat?.id ?: "", 40.dp)
            Column(Modifier.weight(1f).padding(start = 8.dp).clickable(onClick = onInfo)) {
                Text(chat?.title ?: "", style = MaterialTheme.typography.titleMedium)
                Text(
                    when (chat?.type) {
                        "group", "channel" -> stringResource(R.string.members, chat.memberCount)
                        "saved" -> stringResource(R.string.saved_status)
                        else -> stringResource(R.string.direct_status)
                    },
                    style = MaterialTheme.typography.labelSmall,
                    color = MaterialTheme.colorScheme.onSurfaceVariant,
                )
            }
            Box {
                IconButton(onClick = { menu = true }) { Icon(Icons.Default.MoreVert, contentDescription = stringResource(R.string.menu)) }
                DropdownMenu(menu, { menu = false }) {
                    DropdownMenuItem({ Text(stringResource(R.string.info)) }, { menu = false; onInfo() })
                    DropdownMenuItem({ Text(stringResource(if (chat?.muted == true) R.string.unmute else R.string.mute)) }, { menu = false; onMute() })
                    DropdownMenuItem({ Text(stringResource(R.string.archive)) }, { menu = false; onArchive() })
                }
            }
        }
        LazyColumn(Modifier.weight(1f).padding(horizontal = 16.dp), state = list, verticalArrangement = Arrangement.spacedBy(2.dp)) {
            itemsIndexed(messages, key = { _, m -> m.clientMsgId.ifBlank { m.id } }) { index, message ->
                val outgoing = message.senderId == myId
                val prev = messages.getOrNull(index - 1)
                val next = messages.getOrNull(index + 1)
                val first = prev?.senderId != message.senderId
                val last = next?.senderId != message.senderId
                if (index == 0 || day(prev?.createdAt) != day(message.createdAt)) {
                    Text(
                        dayLabel(message.createdAt, stringResource(R.string.today)),
                        modifier = Modifier.fillMaxWidth().padding(vertical = 8.dp),
                        style = MaterialTheme.typography.labelSmall,
                        color = MaterialTheme.colorScheme.onSurfaceVariant,
                    )
                }
                Row(Modifier.fillMaxWidth(), horizontalArrangement = if (outgoing) Arrangement.End else Arrangement.Start) {
                    val bg = if (outgoing) MaterialTheme.colorScheme.primaryContainer else MaterialTheme.colorScheme.surfaceContainerHigh
                    val emojiOnly = message.text.isNotBlank() && message.text.all { !it.isLetterOrDigit() && !it.isWhitespace() }
                    Column(
                        Modifier
                            .widthIn(max = 320.dp)
                            .clip(bubbleShape(outgoing, first, last))
                            .background(bg)
                            .clickable {
                                if (message.state == "failed") onRetry(message) else action = message
                            }
                            .padding(horizontal = 12.dp, vertical = 8.dp),
                    ) {
                        if (!outgoing && chat?.type == "group") {
                            Text(message.senderName, style = MaterialTheme.typography.titleSmall, color = MaterialTheme.colorScheme.primary)
                        }
                        val body = when (message.type) {
                            "photo" -> message.text.ifBlank { stringResource(R.string.photo_message) }
                            "file" -> message.text.ifBlank { stringResource(R.string.file_message) }
                            "voice" -> stringResource(R.string.voice_message)
                            else -> message.text
                        }
                        Text(body, style = MaterialTheme.typography.bodyLarge.copy(fontSize = if (emojiOnly) 32.sp else 16.sp))
                        val mark = if (!outgoing) "" else when (message.state) {
                            "read" -> " ✓✓"
                            "sent" -> " ✓"
                            "pending" -> " …"
                            "failed" -> ""
                            else -> ""
                        }
                        Text(
                            time(message.createdAt) + mark + if (message.editedAt > 0) " · ${stringResource(R.string.edited)}" else "",
                            style = MaterialTheme.typography.labelSmall,
                            color = MaterialTheme.colorScheme.onSurfaceVariant,
                        )
                        if (message.state == "failed") {
                            Text(stringResource(R.string.retry), color = MaterialTheme.colorScheme.error, style = MaterialTheme.typography.labelSmall)
                        }
                    }
                }
            }
        }
        ComposerBar(
            text = draft,
            replyPreview = editing?.text ?: reply?.text,
            editing = editing != null,
            recording = recording,
            recordSeconds = recordSeconds,
            onText = onDraft,
            onAttach = onAttach,
            onSend = onSend,
            onMic = onMic,
            onCancelReply = onCancelReply,
        )
    }
    val selected = action
    if (selected != null) {
        ModalBottomSheet(onDismissRequest = { action = null }, sheetState = rememberModalBottomSheetState()) {
            Row(Modifier.fillMaxWidth().padding(16.dp), horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                listOf("👍", "❤", "😂", "😮").forEach { emoji ->
                    Text(emoji, modifier = Modifier.clickable { onReact(selected, emoji); action = null }.padding(12.dp), fontSize = 22.sp)
                }
            }
            Column(Modifier.padding(16.dp), verticalArrangement = Arrangement.spacedBy(2.dp)) {
                SegmentedItem(stringResource(R.string.reply), "", "") { onReply(selected); action = null }
                SegmentedItem(stringResource(R.string.forward), "", "") { onForward(selected); action = null }
                SegmentedItem(stringResource(R.string.copy), "", "") { clipboard.setText(AnnotatedString(selected.text)); action = null }
                if (selected.senderId == myId) SegmentedItem(stringResource(R.string.edit), "", "") { onEdit(selected); action = null }
                SegmentedItem(stringResource(R.string.pin), "", "") { onPin(selected); action = null }
                SegmentedItem(stringResource(R.string.delete_me), "", "") { onDelete(selected, false); action = null }
                if (selected.senderId == myId) SegmentedItem(stringResource(R.string.delete_everyone), "", "") { onDelete(selected, true); action = null }
            }
        }
    }
}

private fun time(at: Long) = SimpleDateFormat("HH:mm", Locale.getDefault()).format(Date(at))
private fun day(at: Long?) = at?.let { SimpleDateFormat("yyyyMMdd", Locale.getDefault()).format(Date(it)) }
private fun dayLabel(at: Long, todayLabel: String): String {
    val today = SimpleDateFormat("yyyyMMdd", Locale.getDefault()).format(Date())
    return if (day(at) == today) todayLabel
    else SimpleDateFormat("d MMM", Locale.getDefault()).format(Date(at))
}
