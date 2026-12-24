package app.nanogram.messenger.feature.profile

import androidx.compose.foundation.background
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
import androidx.compose.material3.FilterChip
import androidx.compose.material3.Icon
import androidx.compose.material3.IconButton
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.unit.dp
import app.nanogram.messenger.core.designsystem.Avatar
import app.nanogram.messenger.core.designsystem.SegmentedItem
import app.nanogram.messenger.core.model.Chat
import app.nanogram.messenger.core.model.User

@Composable
fun ChatInfoScreen(
    chat: Chat?,
    members: List<Pair<User, String>>,
    onBack: () -> Unit,
    onMute: () -> Unit,
    onSearch: () -> Unit,
    onLeave: () -> Unit,
    onBlock: (User) -> Unit,
    onReport: (User) -> Unit,
) {
    val online = members.count { it.first.online }
    Column(Modifier.fillMaxSize().statusBarsPadding().verticalScroll(rememberScrollState())) {
        Row(verticalAlignment = Alignment.CenterVertically) {
            IconButton(onClick = onBack) { Icon(Icons.AutoMirrored.Filled.ArrowBack, contentDescription = stringResource(R.string.back)) }
        }
        Column(Modifier.fillMaxWidth(), horizontalAlignment = Alignment.CenterHorizontally) {
            Avatar(chat?.title ?: "", chat?.id ?: "", 96.dp)
            Text(chat?.title ?: "", style = MaterialTheme.typography.titleLarge)
            Text(stringResource(R.string.members_online, members.size.coerceAtLeast(chat?.memberCount ?: 0), online), color = MaterialTheme.colorScheme.onSurfaceVariant)
        }
        Row(Modifier.padding(16.dp), horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            FilterChip(chat?.muted != true, onMute, label = { Text(stringResource(if (chat?.muted == true) R.string.sound_off else R.string.sound_on)) })
            FilterChip(false, onSearch, label = { Text(stringResource(R.string.search)) })
            if (chat?.type != "direct" && chat?.type != "saved") {
                FilterChip(false, onLeave, label = { Text(stringResource(R.string.leave)) })
            }
        }
        Column(Modifier.padding(horizontal = 16.dp), verticalArrangement = Arrangement.spacedBy(2.dp)) {
            SegmentedItem(stringResource(R.string.media), "${members.size}", "›") {}
            SegmentedItem(stringResource(R.string.notifications), stringResource(R.string.notifications_on), "") {}
        }
        Text(stringResource(R.string.members), style = MaterialTheme.typography.titleSmall, color = MaterialTheme.colorScheme.primary, modifier = Modifier.padding(16.dp))
        Column(Modifier.padding(horizontal = 16.dp), verticalArrangement = Arrangement.spacedBy(2.dp)) {
            members.forEach { (user, role) ->
                val trailing = when (role) {
                    "owner" -> stringResource(R.string.owner)
                    "admin" -> stringResource(R.string.admin)
                    else -> ""
                }
                SegmentedItem(user.displayName, if (user.online) "online" else "@${user.username}", trailing) {}
            }
        }
        if (chat?.type == "direct" && chat.peerId.isNotBlank()) {
            val peer = members.firstOrNull { it.first.id == chat.peerId }?.first
            if (peer != null) {
                Column(Modifier.padding(16.dp), verticalArrangement = Arrangement.spacedBy(2.dp)) {
                    SegmentedItem(stringResource(R.string.block), "", "") { onBlock(peer) }
                    SegmentedItem(stringResource(R.string.report), stringResource(R.string.report_reason), "") { onReport(peer) }
                }
            }
        }
    }
}

@Composable
fun PhotoViewerScreen(title: String, onBack: () -> Unit, onReply: () -> Unit, onForward: () -> Unit, onSave: () -> Unit) {
    Column(Modifier.fillMaxSize().background(Color.Black)) {
        Row(verticalAlignment = Alignment.CenterVertically) {
            IconButton(onClick = onBack) { Icon(Icons.AutoMirrored.Filled.ArrowBack, contentDescription = stringResource(R.string.back), tint = Color.White) }
            Text(title, color = Color.White, style = MaterialTheme.typography.titleLarge)
        }
        Column(Modifier.weight(1f).fillMaxWidth(), verticalArrangement = Arrangement.Center) {
            androidx.compose.foundation.layout.Box(Modifier.fillMaxWidth().padding(0.dp).background(Color(0xFF334B47)).padding(vertical = 120.dp))
        }
        Row(Modifier.fillMaxWidth().padding(24.dp), horizontalArrangement = Arrangement.SpaceAround) {
            Text(stringResource(R.string.photo_viewer_reply), color = Color.White)
            Text(stringResource(R.string.photo_viewer_forward), color = Color.White)
            Text(stringResource(R.string.photo_viewer_save), color = Color.White)
        }
    }
}
