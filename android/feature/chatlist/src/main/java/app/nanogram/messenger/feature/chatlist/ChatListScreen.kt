package app.nanogram.messenger.feature.chatlist

import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.navigationBarsPadding
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.statusBarsPadding
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.LazyRow
import androidx.compose.foundation.lazy.items
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.filled.Add
import androidx.compose.material.icons.filled.Search
import androidx.compose.material.icons.filled.Settings
import androidx.compose.material3.DropdownMenu
import androidx.compose.material3.DropdownMenuItem
import androidx.compose.material3.FilterChip
import androidx.compose.material3.FloatingActionButton
import androidx.compose.material3.Icon
import androidx.compose.material3.IconButton
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.unit.dp
import app.nanogram.messenger.core.designsystem.ChatRow
import app.nanogram.messenger.core.designsystem.EmptyState
import app.nanogram.messenger.core.model.Chat
import app.nanogram.messenger.core.model.Folder
import java.text.SimpleDateFormat
import java.util.Date
import java.util.Locale

@Composable
fun ChatListScreen(
    chats: List<Chat>,
    folders: List<Folder>,
    connection: String,
    selectedFolder: String,
    onFolder: (String) -> Unit,
    onOpen: (Chat) -> Unit,
    onSearch: () -> Unit,
    onSettings: () -> Unit,
    onNewChat: () -> Unit,
    onNewGroup: () -> Unit,
    onNewChannel: () -> Unit,
) {
    val unread = chats.count { it.unread > 0 && !it.archived }
    var menu by remember { mutableStateOf(false) }
    val visible = chats.filter { chat ->
        when (selectedFolder) {
            "unread" -> chat.unread > 0 && !chat.archived
            "groups" -> chat.type == "group" && !chat.archived
            "archive" -> chat.archived
            "all" -> !chat.archived
            else -> folders.firstOrNull { it.id == selectedFolder }?.chatIds?.contains(chat.id) == true
        }
    }
    Box(Modifier.fillMaxSize().statusBarsPadding()) {
        Column(Modifier.fillMaxSize()) {
            Row(
                Modifier.fillMaxWidth().padding(start = 16.dp, end = 8.dp, top = 12.dp, bottom = 8.dp),
                verticalAlignment = Alignment.CenterVertically,
            ) {
                Column(Modifier.weight(1f)) {
                    Text(stringResource(R.string.app_name), style = MaterialTheme.typography.headlineMedium)
                    if (connection != "connected") {
                        Text(
                            if (connection == "offline") stringResource(R.string.waiting_network) else connection,
                            style = MaterialTheme.typography.bodyMedium,
                            color = MaterialTheme.colorScheme.onSurfaceVariant,
                        )
                    }
                }
                IconButton(onClick = onSearch) { Icon(Icons.Default.Search, contentDescription = stringResource(R.string.search)) }
                IconButton(onClick = onSettings) { Icon(Icons.Default.Settings, contentDescription = stringResource(R.string.settings)) }
            }
            LazyRow(
                Modifier.padding(horizontal = 16.dp, vertical = 4.dp),
                horizontalArrangement = Arrangement.spacedBy(8.dp),
            ) {
                item { FilterChip(selectedFolder == "all", { onFolder("all") }, label = { Text(stringResource(R.string.folder_all)) }) }
                item { FilterChip(selectedFolder == "unread", { onFolder("unread") }, label = { Text(stringResource(R.string.folder_unread, unread)) }) }
                item { FilterChip(selectedFolder == "groups", { onFolder("groups") }, label = { Text(stringResource(R.string.folder_groups)) }) }
                items(folders, key = { it.id }) { folder ->
                    FilterChip(selectedFolder == folder.id, { onFolder(folder.id) }, label = { Text(folder.title) })
                }
                item { FilterChip(selectedFolder == "archive", { onFolder("archive") }, label = { Text(stringResource(R.string.archive)) }) }
            }
            if (visible.isEmpty()) {
                EmptyState(
                    stringResource(R.string.empty_title),
                    stringResource(R.string.empty_body),
                    stringResource(R.string.empty_action),
                    onNewChat,
                )
            } else {
                LazyColumn(Modifier.fillMaxSize()) {
                    items(visible, key = { it.id }) { chat ->
                        val title = if (chat.type == "saved") stringResource(R.string.saved) else chat.title
                        val preview = when {
                            chat.draft.isNotBlank() -> chat.draft
                            chat.type == "group" && chat.lastSenderName.isNotBlank() -> "${chat.lastSenderName}: ${chat.lastText}"
                            else -> chat.lastText
                        }
                        ChatRow(title, preview, formatTime(chat.lastAt), chat.unread, chat.muted, chat.peerId.ifBlank { chat.id }) {
                            onOpen(chat)
                        }
                    }
                }
            }
        }
        Box(Modifier.align(Alignment.BottomEnd).navigationBarsPadding().padding(16.dp)) {
            FloatingActionButton(onClick = { menu = true }) {
                Icon(Icons.Default.Add, contentDescription = stringResource(R.string.new_chat))
            }
            DropdownMenu(expanded = menu, onDismissRequest = { menu = false }) {
                DropdownMenuItem(text = { Text(stringResource(R.string.new_chat)) }, onClick = { menu = false; onNewChat() })
                DropdownMenuItem(text = { Text(stringResource(R.string.new_group)) }, onClick = { menu = false; onNewGroup() })
                DropdownMenuItem(text = { Text(stringResource(R.string.new_channel)) }, onClick = { menu = false; onNewChannel() })
            }
        }
    }
}

private fun formatTime(at: Long): String {
    if (at <= 0L) return ""
    val now = System.currentTimeMillis()
    val day = 24 * 60 * 60 * 1000L
    return when {
        now - at < day -> SimpleDateFormat("HH:mm", Locale.getDefault()).format(Date(at))
        now - at < 6 * day -> SimpleDateFormat("EEE", Locale.getDefault()).format(Date(at))
        else -> SimpleDateFormat("d MMM", Locale.getDefault()).format(Date(at))
    }
}
