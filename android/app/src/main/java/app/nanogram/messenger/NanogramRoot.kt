package app.nanogram.messenger

import android.Manifest
import android.content.pm.PackageManager
import android.media.MediaRecorder
import android.os.Build
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.result.PickVisualMediaRequest
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.isSystemInDarkTheme
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.material3.Surface
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateListOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.LocalContext
import androidx.core.content.ContextCompat
import androidx.navigation3.runtime.NavEntry
import androidx.navigation3.ui.NavDisplay
import app.nanogram.messenger.core.designsystem.NanogramTheme
import app.nanogram.messenger.feature.auth.LoginScreen
import app.nanogram.messenger.feature.auth.RegisterScreen
import app.nanogram.messenger.feature.auth.WelcomeScreen
import app.nanogram.messenger.feature.chat.ChatScreen
import app.nanogram.messenger.feature.chatlist.ChatListScreen
import app.nanogram.messenger.feature.profile.ChatInfoScreen
import app.nanogram.messenger.feature.profile.PhotoViewerScreen
import app.nanogram.messenger.feature.search.NewChatScreen
import app.nanogram.messenger.feature.search.SearchScreen
import app.nanogram.messenger.feature.settings.AccountScreen
import app.nanogram.messenger.feature.settings.AppearanceScreen
import app.nanogram.messenger.feature.settings.LanguageScreen
import app.nanogram.messenger.feature.settings.PrivacyScreen
import app.nanogram.messenger.feature.settings.SettingsScreen
import app.nanogram.messenger.feature.settings.SimpleScreen
import app.nanogram.messenger.feature.settings.StorageScreen
import java.io.File
import java.util.Locale

private sealed interface Dest {
    data object Welcome : Dest
    data object Register : Dest
    data object Login : Dest
    data object Chats : Dest
    data class Chat(val id: String) : Dest
    data object Search : Dest
    data object NewChat : Dest
    data object Settings : Dest
    data object Account : Dest
    data object Privacy : Dest
    data object Appearance : Dest
    data object Storage : Dest
    data object Notifications : Dest
    data object Language : Dest
    data object About : Dest
    data object Devices : Dest
    data class Info(val id: String) : Dest
    data class Photo(val title: String) : Dest
}

@Composable
fun NanogramRoot(model: AppViewModel) {
    val signedIn by model.signedIn.collectAsState()
    val theme by model.theme.collectAsState()
    val wallpaper by model.wallpaper.collectAsState()
    val pureBlack by model.pureBlack.collectAsState()
    val dark = when (theme) {
        "light" -> false
        "dark" -> true
        else -> isSystemInDarkTheme()
    }
    val backStack = remember { mutableStateListOf<Dest>(if (signedIn) Dest.Chats else Dest.Welcome) }
    LaunchedEffect(signedIn) {
        backStack.clear()
        backStack.add(if (signedIn) Dest.Chats else Dest.Welcome)
    }
    NanogramTheme(darkTheme = dark, wallpaperColors = wallpaper, pureBlack = pureBlack) {
        Surface(Modifier.fillMaxSize()) {
            NavDisplay(
                backStack = backStack,
                onBack = { if (backStack.size > 1) backStack.removeAt(backStack.lastIndex) },
                entryProvider = { key ->
                    NavEntry(key) {
                        Screen(key as Dest, model, backStack)
                    }
                },
            )
        }
    }
}

@Composable
private fun Screen(dest: Dest, model: AppViewModel, backStack: MutableList<Dest>) {
    val context = LocalContext.current
    val auth by model.auth.collectAsState()
    when (dest) {
        Dest.Welcome -> WelcomeScreen(
            onRegister = { backStack.add(Dest.Register) },
            onLogin = { backStack.add(Dest.Login) },
        )
        Dest.Register -> RegisterScreen(
            auth.name, auth.username, auth.password,
            error = when (auth.error) {
                "register" -> context.getString(app.nanogram.messenger.feature.auth.R.string.register_error)
                "network" -> context.getString(app.nanogram.messenger.feature.auth.R.string.network_error)
                else -> null
            },
            busy = auth.busy,
            onName = model::setAuthName,
            onUsername = model::setAuthUsername,
            onPassword = model::setAuthPassword,
            onBack = { backStack.removeAt(backStack.lastIndex) },
            onSubmit = { model.register { } },
        )
        Dest.Login -> LoginScreen(
            auth.username, auth.password,
            error = when (auth.error) {
                "login" -> context.getString(app.nanogram.messenger.feature.auth.R.string.auth_error)
                "network" -> context.getString(app.nanogram.messenger.feature.auth.R.string.network_error)
                else -> null
            },
            busy = auth.busy,
            onUsername = model::setAuthUsername,
            onPassword = model::setAuthPassword,
            onBack = { backStack.removeAt(backStack.lastIndex) },
            onSubmit = { model.login { } },
        )
        Dest.Chats -> {
            val chats by model.chats.collectAsState()
            val folders by model.folders.collectAsState()
            val folder by model.folder.collectAsState()
            val connection by model.connection.collectAsState()
            ChatListScreen(
                chats, folders, connection, folder,
                onFolder = { model.folder.value = it },
                onOpen = { chat -> model.openChat(chat); backStack.add(Dest.Chat(chat.id)) },
                onSearch = { backStack.add(Dest.Search) },
                onSettings = { backStack.add(Dest.Settings) },
                onNewChat = { backStack.add(Dest.NewChat) },
                onNewGroup = { model.creating.value = "group"; backStack.add(Dest.NewChat) },
                onNewChannel = { model.creating.value = "channel"; backStack.add(Dest.NewChat) },
            )
        }
        is Dest.Chat -> ChatDestination(model, backStack)
        Dest.Search -> {
            val q by model.searchQuery.collectAsState()
            val filter by model.searchFilter.collectAsState()
            val chats by model.searchChats.collectAsState()
            val messages by model.searchMessages.collectAsState()
            SearchScreen(q, filter, chats, messages, model::runSearch, { model.searchFilter.value = it }, { backStack.removeAt(backStack.lastIndex) }, {
                model.openChat(it); backStack.add(Dest.Chat(it.id))
            }, {
                val chat = model.chats.value.firstOrNull { c -> c.id == it.chatId }
                if (chat != null) { model.openChat(chat); backStack.add(Dest.Chat(chat.id)) }
            })
        }
        Dest.NewChat -> {
            val q by model.searchQuery.collectAsState()
            val people by model.people.collectAsState()
            val creating by model.creating.collectAsState()
            val title by model.groupTitle.collectAsState()
            NewChatScreen(q, people, creating, title, model::searchPeople, { model.groupTitle.value = it }, { backStack.removeAt(backStack.lastIndex) }, { user ->
                if (creating != null) {
                    model.people.value = (model.people.value + user).distinctBy { it.id }
                } else {
                    model.startDirect(user) { chat -> model.openChat(chat); backStack.add(Dest.Chat(chat.id)) }
                }
            }, { model.creating.value = "group" }, { model.creating.value = "channel" }, {
                model.createGroup { chat -> model.openChat(chat); backStack.add(Dest.Chat(chat.id)) }
            })
        }
        Dest.Settings -> {
            val me by model.me.collectAsState()
            val sessions by model.sessions.collectAsState()
            SettingsScreen(me, sessions.size, { backStack.removeAt(backStack.lastIndex) },
                { model.accountName.value = me?.displayName.orEmpty(); model.accountBio.value = me?.bio.orEmpty(); backStack.add(Dest.Account) },
                { model.loadPrivacy(); backStack.add(Dest.Privacy) },
                { backStack.add(Dest.Notifications) },
                { backStack.add(Dest.Appearance) },
                { backStack.add(Dest.Storage) },
                { model.loadPrivacy(); backStack.add(Dest.Devices) },
                { backStack.add(Dest.Language) },
                { backStack.add(Dest.About) },
                { model.logout { } },
                null,
            )
        }
        Dest.Account -> {
            val name by model.accountName.collectAsState()
            val bio by model.accountBio.collectAsState()
            AccountScreen(name, bio, { model.accountName.value = it }, { model.accountBio.value = it }, { backStack.removeAt(backStack.lastIndex) }, { model.saveAccount() })
        }
        Dest.Privacy, Dest.Devices -> {
            val last by model.lastSeen.collectAsState()
            val invites by model.invites.collectAsState()
            val blocked by model.blocked.collectAsState()
            val sessions by model.sessions.collectAsState()
            PrivacyScreen(last, invites, blocked, sessions, { backStack.removeAt(backStack.lastIndex) }, model::cycleLastSeen, model::cycleInvites, { model.deleteAccount { } }, model::revoke)
        }
        Dest.Appearance -> {
            val theme by model.theme.collectAsState()
            val wallpaper by model.wallpaper.collectAsState()
            val pure by model.pureBlack.collectAsState()
            AppearanceScreen(theme, wallpaper, pure, { backStack.removeAt(backStack.lastIndex) }, model::setTheme, model::setWallpaper, model::setPureBlack)
        }
        Dest.Storage -> StorageScreen { backStack.removeAt(backStack.lastIndex) }
        Dest.Notifications -> SimpleScreen(
            context.getString(app.nanogram.messenger.feature.settings.R.string.notifications),
            context.getString(app.nanogram.messenger.feature.settings.R.string.notify_fallback),
            { backStack.removeAt(backStack.lastIndex) },
        )
        Dest.Language -> LanguageScreen({ backStack.removeAt(backStack.lastIndex) }, {
            model.setLanguage("en")
            setLocale(context, "en")
        }, {
            model.setLanguage("ru")
            setLocale(context, "ru")
        })
        Dest.About -> SimpleScreen(
            context.getString(app.nanogram.messenger.feature.settings.R.string.about),
            context.getString(app.nanogram.messenger.feature.settings.R.string.about_sub),
            { backStack.removeAt(backStack.lastIndex) },
        )
        is Dest.Info -> {
            val chat by model.currentChat.collectAsState()
            val members by model.members.collectAsState()
            LaunchedEffect(dest.id) { model.loadInfo(dest.id) }
            ChatInfoScreen(chat, members, { backStack.removeAt(backStack.lastIndex) }, model::mute, { backStack.add(Dest.Search) }, {
                model.leave(); backStack.clear(); backStack.add(Dest.Chats)
            }, model::block, model::report)
        }
        is Dest.Photo -> PhotoViewerScreen(dest.title, { backStack.removeAt(backStack.lastIndex) }, {}, {}, {})
    }
}

@Composable
private fun ChatDestination(model: AppViewModel, backStack: MutableList<Dest>) {
    val context = LocalContext.current
    val chat by model.currentChat.collectAsState()
    val messages by model.messages.collectAsState()
    val me by model.me.collectAsState()
    val draft by model.draft.collectAsState()
    val reply by model.reply.collectAsState()
    val editing by model.editing.collectAsState()
    val recording by model.recording.collectAsState()
    val seconds by model.recordSeconds.collectAsState()
    var recorder by remember { mutableStateOf<MediaRecorder?>(null) }
    var recordFile by remember { mutableStateOf<File?>(null) }
    val picker = rememberLauncherForActivityResult(ActivityResultContracts.PickVisualMedia()) { uri ->
        if (uri != null) {
            context.contentResolver.openInputStream(uri)?.use { input ->
                model.sendBytes(input.readBytes(), context.contentResolver.getType(uri) ?: "image/jpeg", "photo", "")
            }
        }
    }
    val filePicker = rememberLauncherForActivityResult(ActivityResultContracts.GetContent()) { uri ->
        if (uri != null) {
            context.contentResolver.openInputStream(uri)?.use { input ->
                model.sendBytes(input.readBytes(), context.contentResolver.getType(uri) ?: "application/octet-stream", "file", uri.lastPathSegment ?: "file")
            }
        }
    }
    val micPermission = rememberLauncherForActivityResult(ActivityResultContracts.RequestPermission()) { granted ->
        if (granted) startRecorder(context, model) { r, f -> recorder = r; recordFile = f }
    }
    ChatScreen(
        chat, messages, me?.id.orEmpty(), draft, reply, editing, recording, seconds,
        onBack = { backStack.removeAt(backStack.lastIndex) },
        onInfo = { chat?.id?.let { backStack.add(Dest.Info(it)) } },
        onDraft = model::setDraft,
        onSend = {
            if (recording) {
                recorder?.runCatching { stop(); release() }
                recorder = null
                val bytes = recordFile?.takeIf { it.exists() }?.readBytes()
                model.finishRecording(bytes)
            } else model.send()
        },
        onAttach = { picker.launch(PickVisualMediaRequest(ActivityResultContracts.PickVisualMedia.ImageOnly)) },
        onMic = {
            if (ContextCompat.checkSelfPermission(context, Manifest.permission.RECORD_AUDIO) == PackageManager.PERMISSION_GRANTED) {
                startRecorder(context, model) { r, f -> recorder = r; recordFile = f }
            } else micPermission.launch(Manifest.permission.RECORD_AUDIO)
        },
        onReply = { model.reply.value = it },
        onEdit = { model.editing.value = it; model.draft.value = it.text },
        onCancelReply = { model.reply.value = null; model.editing.value = null },
        onReact = model::react,
        onPin = model::pin,
        onDelete = model::delete,
        onForward = { msg -> model.chats.value.firstOrNull { it.id != msg.chatId }?.let { model.forward(msg, it.id) } },
        onRetry = model::retry,
        onOpenPhoto = { backStack.add(Dest.Photo(chat?.title ?: "")) },
        onMute = model::mute,
        onArchive = { model.archive(); backStack.removeAt(backStack.lastIndex) },
    )
}

private fun startRecorder(context: android.content.Context, model: AppViewModel, ready: (MediaRecorder, File) -> Unit) {
    val file = File(context.cacheDir, "voice-${System.currentTimeMillis()}.m4a")
    val recorder = if (Build.VERSION.SDK_INT >= 31) MediaRecorder(context) else MediaRecorder()
    recorder.setAudioSource(MediaRecorder.AudioSource.MIC)
    recorder.setOutputFormat(MediaRecorder.OutputFormat.MPEG_4)
    recorder.setAudioEncoder(MediaRecorder.AudioEncoder.AAC)
    recorder.setOutputFile(file.absolutePath)
    recorder.prepare()
    recorder.start()
    model.startRecording()
    ready(recorder, file)
}

private fun setLocale(context: android.content.Context, tag: String) {
    val locale = Locale.forLanguageTag(tag)
    Locale.setDefault(locale)
    val config = context.resources.configuration
    config.setLocale(locale)
    context.resources.updateConfiguration(config, context.resources.displayMetrics)
    (context as? android.app.Activity)?.recreate()
}
