package app.nanogram.messenger.feature.settings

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
import app.nanogram.messenger.core.designsystem.Avatar
import app.nanogram.messenger.core.designsystem.SegmentedItem
import app.nanogram.messenger.core.model.SessionInfo
import app.nanogram.messenger.core.model.User

@Composable
fun SettingsScreen(
    user: User?,
    sessionCount: Int,
    onBack: () -> Unit,
    onAccount: () -> Unit,
    onPrivacy: () -> Unit,
    onNotifications: () -> Unit,
    onAppearance: () -> Unit,
    onStorage: () -> Unit,
    onDevices: () -> Unit,
    onLanguage: () -> Unit,
    onAbout: () -> Unit,
    onLogout: () -> Unit,
    onGallery: (() -> Unit)?,
) {
    Column(Modifier.fillMaxSize().statusBarsPadding().verticalScroll(rememberScrollState())) {
        Row(verticalAlignment = Alignment.CenterVertically) {
            IconButton(onClick = onBack) { Icon(Icons.AutoMirrored.Filled.ArrowBack, contentDescription = stringResource(R.string.back)) }
            Text(stringResource(R.string.settings), style = MaterialTheme.typography.titleLarge)
        }
        Column(Modifier.fillMaxWidth().padding(vertical = 8.dp), horizontalAlignment = Alignment.CenterHorizontally) {
            Avatar(user?.displayName ?: "", user?.id ?: "", 96.dp)
            Text(user?.displayName ?: "", style = MaterialTheme.typography.titleLarge)
            Text("@${user?.username ?: ""}", color = MaterialTheme.colorScheme.onSurfaceVariant)
        }
        Column(Modifier.padding(horizontal = 16.dp, vertical = 4.dp), verticalArrangement = Arrangement.spacedBy(2.dp)) {
            SegmentedItem(stringResource(R.string.account), stringResource(R.string.account_sub), "›", onAccount)
            SegmentedItem(stringResource(R.string.privacy), stringResource(R.string.privacy_sub), "›", onPrivacy)
            SegmentedItem(stringResource(R.string.notifications), stringResource(R.string.notifications_sub), "›", onNotifications)
        }
        Column(Modifier.padding(horizontal = 16.dp, vertical = 4.dp), verticalArrangement = Arrangement.spacedBy(2.dp)) {
            SegmentedItem(stringResource(R.string.appearance), stringResource(R.string.appearance_sub), "›", onAppearance)
            SegmentedItem(stringResource(R.string.storage), stringResource(R.string.storage_sub), "›", onStorage)
            SegmentedItem(stringResource(R.string.devices), stringResource(R.plurals.devices_sub, sessionCount, sessionCount), "›", onDevices)
            SegmentedItem(stringResource(R.string.language), stringResource(R.string.language_sub), "›", onLanguage)
            SegmentedItem(stringResource(R.string.about), stringResource(R.string.about_sub), "›", onAbout)
            if (onGallery != null) SegmentedItem(stringResource(R.string.gallery), "", "›", onGallery)
            SegmentedItem(stringResource(R.string.logout), "", "", onLogout)
        }
    }
}

@Composable
fun AppearanceScreen(
    theme: String,
    wallpaper: Boolean,
    pureBlack: Boolean,
    onBack: () -> Unit,
    onTheme: (String) -> Unit,
    onWallpaper: (Boolean) -> Unit,
    onPureBlack: (Boolean) -> Unit,
) {
    Column(Modifier.fillMaxSize().statusBarsPadding()) {
        Top(stringResource(R.string.appearance), onBack)
        Row(Modifier.padding(16.dp), horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            FilterChip(theme == "system", { onTheme("system") }, { Text(stringResource(R.string.theme_system)) })
            FilterChip(theme == "light", { onTheme("light") }, { Text(stringResource(R.string.theme_light)) })
            FilterChip(theme == "dark", { onTheme("dark") }, { Text(stringResource(R.string.theme_dark)) })
        }
        Column(Modifier.padding(16.dp), verticalArrangement = Arrangement.spacedBy(2.dp)) {
            SegmentedItem(stringResource(R.string.wallpaper_colors), stringResource(R.string.wallpaper_sub), stringResource(if (wallpaper) R.string.on else R.string.off)) { onWallpaper(!wallpaper) }
            SegmentedItem(stringResource(R.string.pure_black), stringResource(R.string.pure_black_sub), stringResource(if (pureBlack) R.string.on else R.string.off)) { onPureBlack(!pureBlack) }
            SegmentedItem(stringResource(R.string.text_size), stringResource(R.string.text_size_value), "Aa") {}
            SegmentedItem(stringResource(R.string.reduce_motion), stringResource(R.string.reduce_motion_sub), stringResource(R.string.system_value)) {}
        }
    }
}

@Composable
fun PrivacyScreen(
    lastSeen: String,
    invites: String,
    blocked: List<User>,
    sessions: List<SessionInfo>,
    onBack: () -> Unit,
    onLastSeen: () -> Unit,
    onInvites: () -> Unit,
    onDelete: () -> Unit,
    onRevoke: (String) -> Unit,
) {
    Column(Modifier.fillMaxSize().statusBarsPadding().verticalScroll(rememberScrollState())) {
        Top(stringResource(R.string.privacy), onBack)
        Column(Modifier.padding(16.dp), verticalArrangement = Arrangement.spacedBy(2.dp)) {
            SegmentedItem(stringResource(R.string.last_seen), lastSeen, "", onLastSeen)
            SegmentedItem(stringResource(R.string.group_invites), invites, "", onInvites)
            SegmentedItem(stringResource(R.string.blocked), "${blocked.size}", "›") {}
        }
        Text(stringResource(R.string.devices), style = MaterialTheme.typography.titleSmall, color = MaterialTheme.colorScheme.primary, modifier = Modifier.padding(16.dp))
        Column(Modifier.padding(horizontal = 16.dp), verticalArrangement = Arrangement.spacedBy(2.dp)) {
            sessions.forEach { session ->
                SegmentedItem(
                    session.deviceName + if (session.current) " · ${stringResource(R.string.this_device)}" else "",
                    "",
                    if (session.current) "" else stringResource(R.string.end_session),
                ) { if (!session.current) onRevoke(session.id) }
            }
            SegmentedItem(stringResource(R.string.delete_account), stringResource(R.string.delete_account_sub), "", onDelete)
        }
    }
}

@Composable
fun StorageScreen(onBack: () -> Unit) {
    Column(Modifier.fillMaxSize().statusBarsPadding().verticalScroll(rememberScrollState())) {
        Top(stringResource(R.string.storage), onBack)
        Text(stringResource(R.string.storage_section), color = MaterialTheme.colorScheme.primary, style = MaterialTheme.typography.titleSmall, modifier = Modifier.padding(16.dp))
        Column(Modifier.padding(horizontal = 16.dp), verticalArrangement = Arrangement.spacedBy(2.dp)) {
            SegmentedItem(stringResource(R.string.cache), "", "") {}
            SegmentedItem(stringResource(R.string.keep_media), stringResource(R.string.keep_media_value), "") {}
            SegmentedItem(stringResource(R.string.max_cache), stringResource(R.string.max_cache_value), "") {}
        }
        Text(stringResource(R.string.autodownload), color = MaterialTheme.colorScheme.primary, style = MaterialTheme.typography.titleSmall, modifier = Modifier.padding(16.dp))
        Column(Modifier.padding(horizontal = 16.dp), verticalArrangement = Arrangement.spacedBy(2.dp)) {
            SegmentedItem(stringResource(R.string.mobile), stringResource(R.string.mobile_value), "") {}
            SegmentedItem(stringResource(R.string.wifi), stringResource(R.string.wifi_value), "") {}
            SegmentedItem(stringResource(R.string.roaming), stringResource(R.string.roaming_value), "") {}
        }
        Text(stringResource(R.string.traffic), color = MaterialTheme.colorScheme.primary, style = MaterialTheme.typography.titleSmall, modifier = Modifier.padding(16.dp))
        Column(Modifier.padding(horizontal = 16.dp), verticalArrangement = Arrangement.spacedBy(2.dp)) {
            SegmentedItem(stringResource(R.string.data_saver), stringResource(R.string.off), "") {}
        }
    }
}

@Composable
fun AccountScreen(name: String, bio: String, onName: (String) -> Unit, onBio: (String) -> Unit, onBack: () -> Unit, onSave: () -> Unit) {
    Column(Modifier.fillMaxSize().statusBarsPadding().padding(bottom = 24.dp)) {
        Top(stringResource(R.string.account), onBack)
        OutlinedTextField(name, onName, label = { Text(stringResource(R.string.name)) }, modifier = Modifier.fillMaxWidth().padding(horizontal = 24.dp, vertical = 8.dp))
        OutlinedTextField(bio, onBio, label = { Text(stringResource(R.string.bio)) }, modifier = Modifier.fillMaxWidth().padding(horizontal = 24.dp, vertical = 8.dp))
        Button(onClick = onSave, modifier = Modifier.padding(24.dp)) { Text(stringResource(R.string.save)) }
    }
}

@Composable
fun SimpleScreen(title: String, body: String, onBack: () -> Unit, extra: @Composable () -> Unit = {}) {
    Column(Modifier.fillMaxSize().statusBarsPadding()) {
        Top(title, onBack)
        Text(body, modifier = Modifier.padding(24.dp), style = MaterialTheme.typography.bodyLarge)
        extra()
    }
}

@Composable
fun LanguageScreen(onBack: () -> Unit, onEnglish: () -> Unit, onRussian: () -> Unit) {
    Column(Modifier.fillMaxSize().statusBarsPadding()) {
        Top(stringResource(R.string.language), onBack)
        Column(Modifier.padding(16.dp), verticalArrangement = Arrangement.spacedBy(2.dp)) {
            SegmentedItem(stringResource(R.string.english), "", "", onEnglish)
            SegmentedItem(stringResource(R.string.russian), "", "", onRussian)
        }
    }
}

@Composable
private fun Top(title: String, onBack: () -> Unit) {
    Row(verticalAlignment = Alignment.CenterVertically) {
        IconButton(onClick = onBack) { Icon(Icons.AutoMirrored.Filled.ArrowBack, contentDescription = stringResource(R.string.back)) }
        Text(title, style = MaterialTheme.typography.titleLarge)
    }
}
