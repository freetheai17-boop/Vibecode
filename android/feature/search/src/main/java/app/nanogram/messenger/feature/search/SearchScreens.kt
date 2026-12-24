package app.nanogram.messenger.feature.search

import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.statusBarsPadding
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.automirrored.filled.ArrowBack
import androidx.compose.material3.Button
import androidx.compose.material3.FilterChip
import androidx.compose.material3.Icon
import androidx.compose.material3.IconButton
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.unit.dp
import app.nanogram.messenger.core.designsystem.SegmentedItem
import app.nanogram.messenger.core.model.Chat
import app.nanogram.messenger.core.model.Message
import app.nanogram.messenger.core.model.User

@Composable
fun SearchScreen(
    query: String,
    filter: String,
    chats: List<Chat>,
    messages: List<Message>,
    onQuery: (String) -> Unit,
    onFilter: (String) -> Unit,
    onBack: () -> Unit,
    onChat: (Chat) -> Unit,
    onMessage: (Message) -> Unit,
) {
    Column(Modifier.fillMaxSize().statusBarsPadding()) {
        Row(verticalAlignment = Alignment.CenterVertically) {
            IconButton(onClick = onBack) { Icon(Icons.AutoMirrored.Filled.ArrowBack, contentDescription = stringResource(R.string.back)) }
            Text(stringResource(R.string.search), style = MaterialTheme.typography.titleLarge)
        }
        OutlinedTextField(query, onQuery, label = { Text(stringResource(R.string.query)) }, modifier = Modifier.fillMaxWidth().padding(horizontal = 24.dp))
        Row(Modifier.padding(16.dp), horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            listOf("all" to R.string.all, "photo" to R.string.photos, "file" to R.string.files, "links" to R.string.links).forEach { (id, label) ->
                FilterChip(filter == id, { onFilter(id) }, label = { Text(stringResource(label)) })
            }
        }
        Column(Modifier.verticalScroll(rememberScrollState()).padding(horizontal = 16.dp), verticalArrangement = Arrangement.spacedBy(2.dp)) {
            Text(stringResource(R.string.chats), style = MaterialTheme.typography.titleSmall, color = MaterialTheme.colorScheme.primary, modifier = Modifier.padding(8.dp))
            chats.forEach { chat -> SegmentedItem(chat.title, chat.type, "") { onChat(chat) } }
            Text(stringResource(R.string.messages), style = MaterialTheme.typography.titleSmall, color = MaterialTheme.colorScheme.primary, modifier = Modifier.padding(8.dp))
            messages.filter {
                when (filter) {
                    "photo" -> it.type == "photo"
                    "file" -> it.type == "file"
                    "links" -> it.text.contains("http")
                    else -> true
                }
            }.forEach { msg -> SegmentedItem(msg.senderName, msg.text, "") { onMessage(msg) } }
        }
    }
}

@Composable
fun NewChatScreen(
    query: String,
    users: List<User>,
    creating: String?,
    title: String,
    onQuery: (String) -> Unit,
    onTitle: (String) -> Unit,
    onBack: () -> Unit,
    onUser: (User) -> Unit,
    onGroup: () -> Unit,
    onChannel: () -> Unit,
    onCreate: () -> Unit,
) {
    Column(Modifier.fillMaxSize().statusBarsPadding()) {
        Row(verticalAlignment = Alignment.CenterVertically) {
            IconButton(onClick = onBack) { Icon(Icons.AutoMirrored.Filled.ArrowBack, contentDescription = stringResource(R.string.back)) }
            Text(stringResource(R.string.new_chat), style = MaterialTheme.typography.titleLarge)
        }
        OutlinedTextField(query, onQuery, label = { Text(stringResource(R.string.search_name)) }, modifier = Modifier.fillMaxWidth().padding(horizontal = 24.dp))
        Column(Modifier.padding(16.dp), verticalArrangement = Arrangement.spacedBy(2.dp)) {
            SegmentedItem(stringResource(R.string.new_group), stringResource(R.string.new_group_sub), "") { onGroup() }
            SegmentedItem(stringResource(R.string.new_channel), stringResource(R.string.new_channel_sub), "") { onChannel() }
        }
        if (creating != null) {
            OutlinedTextField(title, onTitle, label = { Text(stringResource(R.string.group_title)) }, modifier = Modifier.fillMaxWidth().padding(horizontal = 24.dp))
            Button(onClick = onCreate, modifier = Modifier.padding(24.dp)) { Text(stringResource(R.string.create)) }
        }
        Text(stringResource(R.string.contacts), style = MaterialTheme.typography.titleSmall, color = MaterialTheme.colorScheme.primary, modifier = Modifier.padding(horizontal = 24.dp, vertical = 8.dp))
        Column(Modifier.padding(horizontal = 16.dp), verticalArrangement = Arrangement.spacedBy(2.dp)) {
            users.forEach { user ->
                SegmentedItem(user.displayName, if (user.online) "@${user.username}" else "@${user.username}", "") { onUser(user) }
            }
        }
    }
}
