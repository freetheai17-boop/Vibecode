package app.nanogram.messenger

import androidx.lifecycle.ViewModel
import androidx.lifecycle.viewModelScope
import app.nanogram.messenger.core.data.NanogramRepository
import app.nanogram.messenger.core.data.PrefsStore
import app.nanogram.messenger.core.model.Chat
import app.nanogram.messenger.core.model.Folder
import app.nanogram.messenger.core.model.Message
import app.nanogram.messenger.core.model.SessionInfo
import app.nanogram.messenger.core.model.User
import dagger.hilt.android.lifecycle.HiltViewModel
import kotlinx.coroutines.Job
import kotlinx.coroutines.delay
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.SharingStarted
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.stateIn
import kotlinx.coroutines.isActive
import kotlinx.coroutines.launch
import javax.inject.Inject

data class AuthForm(
    val name: String = "",
    val username: String = "",
    val password: String = "",
    val error: String? = null,
    val busy: Boolean = false,
)

@HiltViewModel
class AppViewModel @Inject constructor(
    private val repo: NanogramRepository,
    private val prefs: PrefsStore,
) : ViewModel() {
    val signedIn = repo.signedIn.stateIn(viewModelScope, SharingStarted.Eagerly, false)
    val chats = repo.chats.stateIn(viewModelScope, SharingStarted.Eagerly, emptyList())
    val connection = repo.connection.stateIn(viewModelScope, SharingStarted.Eagerly, "connected")

    val auth = MutableStateFlow(AuthForm())
    val folder = MutableStateFlow("all")
    val folders = MutableStateFlow<List<Folder>>(emptyList())
    val me = MutableStateFlow<User?>(null)
    val messages = MutableStateFlow<List<Message>>(emptyList())
    val currentChat = MutableStateFlow<Chat?>(null)
    val draft = MutableStateFlow("")
    val reply = MutableStateFlow<Message?>(null)
    val editing = MutableStateFlow<Message?>(null)
    val recording = MutableStateFlow(false)
    val recordSeconds = MutableStateFlow(0)
    val searchQuery = MutableStateFlow("")
    val searchFilter = MutableStateFlow("all")
    val searchChats = MutableStateFlow<List<Chat>>(emptyList())
    val searchMessages = MutableStateFlow<List<Message>>(emptyList())
    val people = MutableStateFlow<List<User>>(emptyList())
    val creating = MutableStateFlow<String?>(null)
    val groupTitle = MutableStateFlow("")
    val members = MutableStateFlow<List<Pair<User, String>>>(emptyList())
    val sessions = MutableStateFlow<List<SessionInfo>>(emptyList())
    val blocked = MutableStateFlow<List<User>>(emptyList())
    val lastSeen = MutableStateFlow("contacts")
    val invites = MutableStateFlow("contacts")
    val theme = MutableStateFlow("system")
    val wallpaper = MutableStateFlow(true)
    val pureBlack = MutableStateFlow(false)
    val accountName = MutableStateFlow("")
    val accountBio = MutableStateFlow("")

    private var chatJob: Job? = null
    private var liveJob: Job? = null
    private var recordJob: Job? = null

    init {
        viewModelScope.launch {
            signedIn.collect {
                if (it) {
                    refresh()
                    startLive()
                }
            }
        }
        viewModelScope.launch { prefs.theme.collect { theme.value = it } }
        viewModelScope.launch { prefs.wallpaper.collect { wallpaper.value = it } }
        viewModelScope.launch { prefs.pureBlack.collect { pureBlack.value = it } }
    }

    fun setTheme(value: String) {
        theme.value = value
        viewModelScope.launch { prefs.setTheme(value) }
    }

    fun setWallpaper(value: Boolean) {
        wallpaper.value = value
        viewModelScope.launch { prefs.setWallpaper(value) }
    }

    fun setPureBlack(value: Boolean) {
        pureBlack.value = value
        viewModelScope.launch { prefs.setPureBlack(value) }
    }

    fun setLanguage(value: String) {
        viewModelScope.launch { prefs.setLanguage(value) }
    }

    fun onForeground() {
        viewModelScope.launch {
            if (signedIn.value) {
                refresh()
                startLive()
            }
        }
    }

    fun refresh() {
        viewModelScope.launch {
            repo.refreshAll()
            me.value = repo.currentUser()
            folders.value = runCatching { repo.folders() }.getOrDefault(emptyList())
            sessions.value = runCatching { repo.sessions() }.getOrDefault(emptyList())
        }
    }

    private fun startLive() {
        if (liveJob?.isActive == true) return
        liveJob = viewModelScope.launch {
            while (isActive && signedIn.value) {
                repo.pollOnce()
                currentChat.value?.id?.let { repo.openChat(it) }
                delay(500)
            }
        }
    }

    fun setAuthName(v: String) { auth.value = auth.value.copy(name = v) }
    fun setAuthUsername(v: String) { auth.value = auth.value.copy(username = v) }
    fun setAuthPassword(v: String) { auth.value = auth.value.copy(password = v) }

    fun register(onDone: () -> Unit) {
        viewModelScope.launch {
            auth.value = auth.value.copy(busy = true, error = null)
            try {
                android.util.Log.i("Nanogram", "register start")
                repo.register(auth.value.username, auth.value.name, auth.value.password)
                android.util.Log.i("Nanogram", "register ok")
                auth.value = AuthForm()
                onDone()
            } catch (e: Exception) {
                android.util.Log.e("Nanogram", "register failed", e)
                val code = if (e is java.io.IOException) "network" else "register"
                auth.value = auth.value.copy(busy = false, error = code)
            }
        }
    }

    fun login(onDone: () -> Unit) {
        viewModelScope.launch {
            auth.value = auth.value.copy(busy = true, error = null)
            try {
                repo.login(auth.value.username, auth.value.password)
                auth.value = AuthForm()
                onDone()
            } catch (e: Exception) {
                val code = if (e is java.io.IOException) "network" else "login"
                auth.value = auth.value.copy(busy = false, error = code)
            }
        }
    }

    fun logout(onDone: () -> Unit) {
        viewModelScope.launch {
            liveJob?.cancel()
            repo.logout()
            onDone()
        }
    }

    fun openChat(chat: Chat) {
        currentChat.value = chat
        draft.value = chat.draft
        reply.value = null
        editing.value = null
        chatJob?.cancel()
        chatJob = viewModelScope.launch {
            repo.openChat(chat.id)
            launch { repo.messages(chat.id).collect { messages.value = it } }
            launch { repo.chat(chat.id).collect { if (it != null) currentChat.value = it } }
        }
    }

    fun setDraft(value: String) {
        draft.value = value
        currentChat.value?.id?.let { id -> viewModelScope.launch { repo.setDraft(id, value) } }
        currentChat.value?.id?.let { id -> viewModelScope.launch { repo.typing(id, value.isNotBlank()) } }
    }

    fun send() {
        val chatId = currentChat.value?.id ?: return
        val text = draft.value.trim()
        val edit = editing.value
        viewModelScope.launch {
            if (edit != null) {
                repo.edit(chatId, edit.id, text)
                editing.value = null
            } else if (text.isNotEmpty()) {
                repo.sendText(chatId, text, reply.value?.id.orEmpty())
            }
            draft.value = ""
            reply.value = null
            repo.setDraft(chatId, "")
        }
    }

    fun sendBytes(bytes: ByteArray, mime: String, type: String, name: String) {
        val chatId = currentChat.value?.id ?: return
        viewModelScope.launch { repo.sendMedia(chatId, bytes, mime, type, name, 0, 0, 0) }
    }

    fun startRecording() {
        recording.value = true
        recordSeconds.value = 0
        recordJob?.cancel()
        recordJob = viewModelScope.launch {
            while (isActive && recording.value) {
                delay(1000)
                recordSeconds.value += 1
            }
        }
    }

    fun finishRecording(bytes: ByteArray?) {
        recording.value = false
        recordJob?.cancel()
        if (bytes != null && bytes.isNotEmpty()) sendBytes(bytes, "audio/mp4", "voice", "")
    }

    fun searchPeople(q: String) {
        searchQuery.value = q
        viewModelScope.launch { people.value = if (q.length >= 2) repo.searchUsers(q) else emptyList() }
    }

    fun runSearch(q: String) {
        searchQuery.value = q
        viewModelScope.launch {
            val (c, m) = repo.search(q)
            searchChats.value = c
            searchMessages.value = m
        }
    }

    fun startDirect(user: User, onOpen: (Chat) -> Unit) {
        viewModelScope.launch { onOpen(repo.startDirect(user.id)) }
    }

    fun createGroup(onOpen: (Chat) -> Unit) {
        val type = creating.value ?: return
        viewModelScope.launch {
            val chat = repo.createGroup(groupTitle.value.ifBlank { type }, type, people.value.map { it.id }.take(5))
            creating.value = null
            onOpen(chat)
        }
    }

    fun loadInfo(chatId: String) {
        viewModelScope.launch { members.value = repo.members(chatId) }
    }

    fun loadPrivacy() {
        viewModelScope.launch {
            val p = repo.privacy()
            lastSeen.value = p.first
            invites.value = p.second
            blocked.value = repo.blocks()
            sessions.value = repo.sessions()
        }
    }

    fun cycleLastSeen() {
        val next = when (lastSeen.value) {
            "everyone" -> "contacts"
            "contacts" -> "nobody"
            else -> "everyone"
        }
        viewModelScope.launch {
            repo.updatePrivacy(next, invites.value)
            lastSeen.value = next
        }
    }

    fun cycleInvites() {
        val next = when (invites.value) {
            "everyone" -> "contacts"
            "contacts" -> "nobody"
            else -> "everyone"
        }
        viewModelScope.launch {
            repo.updatePrivacy(lastSeen.value, next)
            invites.value = next
        }
    }

    fun saveAccount() {
        viewModelScope.launch {
            repo.updateProfile(accountName.value, accountBio.value, lastSeen.value)
            me.value = repo.currentUser()
        }
    }

    fun react(message: Message, emoji: String) = viewModelScope.launch { repo.react(message.chatId, message.id, emoji) }
    fun pin(message: Message) = viewModelScope.launch { repo.pin(message.chatId, message.id) }
    fun delete(message: Message, everyone: Boolean) = viewModelScope.launch { repo.deleteMessage(message.chatId, message.id, everyone) }
    fun retry(message: Message) = viewModelScope.launch { repo.retry(message.clientMsgId) }
    fun mute() = viewModelScope.launch { currentChat.value?.let { repo.updateChat(it.id, muted = !it.muted) } }
    fun archive() = viewModelScope.launch { currentChat.value?.let { repo.updateChat(it.id, archived = true) } }
    fun leave() = viewModelScope.launch { currentChat.value?.let { repo.leave(it.id) } }
    fun block(user: User) = viewModelScope.launch { repo.block(user.id) }
    fun report(user: User) = viewModelScope.launch { repo.report(user.id, "abuse") }
    fun revoke(id: String) = viewModelScope.launch { repo.revokeSession(id); sessions.value = repo.sessions() }
    fun deleteAccount(onDone: () -> Unit) = viewModelScope.launch { repo.deleteAccount(); onDone() }
    fun forward(message: Message, toChatId: String) = viewModelScope.launch { repo.forward(message.chatId, message.id, toChatId) }
}
