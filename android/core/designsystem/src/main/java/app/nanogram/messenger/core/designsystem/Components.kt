package app.nanogram.messenger.core.designsystem

import androidx.compose.foundation.background
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.semantics.contentDescription
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.dp

@Composable
fun NanogramMark(size: Dp = 96.dp) {
    Box(
        Modifier
            .size(size)
            .clip(RoundedCornerShape(topStart = size * 0.4f, topEnd = size * 0.4f, bottomEnd = size * 0.4f, bottomStart = size * 0.08f))
            .background(MaterialTheme.colorScheme.primary),
        contentAlignment = Alignment.Center,
    ) {
        Box(
            Modifier
                .size(size * 0.2f)
                .clip(CircleShape)
                .background(MaterialTheme.colorScheme.primaryContainer),
        )
    }
}

@Composable
fun Avatar(name: String, id: String, size: Dp = 56.dp) {
    val colors = listOf(
        MaterialTheme.colorScheme.primaryContainer to MaterialTheme.colorScheme.onPrimaryContainer,
        MaterialTheme.colorScheme.secondaryContainer to MaterialTheme.colorScheme.onSecondaryContainer,
        MaterialTheme.colorScheme.tertiaryContainer to MaterialTheme.colorScheme.onTertiaryContainer,
    )
    val pair = colors[(id.hashCode().and(0x7fffffff)) % colors.size]
    val initials = name.trim().split(" ").filter { it.isNotBlank() }.take(2).joinToString("") { it.first().uppercase() }
        .ifBlank { "?" }
    Box(
        Modifier.size(size).clip(CircleShape).background(pair.first),
        contentAlignment = Alignment.Center,
    ) {
        Text(initials, color = pair.second, style = MaterialTheme.typography.titleSmall, fontWeight = FontWeight.SemiBold)
    }
}

@Composable
fun ChatRow(
    title: String,
    preview: String,
    time: String,
    unread: Int,
    muted: Boolean,
    avatarId: String,
    onClick: () -> Unit,
) {
    Row(
        Modifier.fillMaxWidth().height(76.dp).clickable(onClick = onClick).padding(horizontal = 16.dp),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        Avatar(title, avatarId, 56.dp)
        Spacer(Modifier.width(12.dp))
        Column(Modifier.weight(1f)) {
            Text(
                title,
                style = MaterialTheme.typography.titleMedium,
                fontWeight = if (unread > 0) FontWeight.Bold else FontWeight.Medium,
                maxLines = 1,
                overflow = TextOverflow.Ellipsis,
            )
            Text(
                preview,
                style = MaterialTheme.typography.bodyMedium,
                color = MaterialTheme.colorScheme.onSurfaceVariant,
                maxLines = 1,
                overflow = TextOverflow.Ellipsis,
            )
        }
        Column(horizontalAlignment = Alignment.End, verticalArrangement = Arrangement.spacedBy(6.dp)) {
            Text(time, style = MaterialTheme.typography.labelSmall, color = MaterialTheme.colorScheme.onSurfaceVariant)
            if (unread > 0) {
                val bg = if (muted) MaterialTheme.colorScheme.outlineVariant else MaterialTheme.colorScheme.primary
                val fg = if (muted) MaterialTheme.colorScheme.onSurface else MaterialTheme.colorScheme.onPrimary
                Box(
                    Modifier.height(20.dp).clip(RoundedCornerShape(10.dp)).background(bg).padding(horizontal = 6.dp),
                    contentAlignment = Alignment.Center,
                ) {
                    Text("$unread", color = fg, style = MaterialTheme.typography.labelSmall)
                }
            }
        }
    }
}

@Composable
fun SegmentedItem(
    title: String,
    subtitle: String,
    trailing: String = "›",
    onClick: () -> Unit,
) {
    Row(
        Modifier
            .fillMaxWidth()
            .clip(RoundedCornerShape(4.dp))
            .background(MaterialTheme.colorScheme.surfaceContainer)
            .clickable(onClick = onClick)
            .padding(horizontal = 16.dp, vertical = 12.dp),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        Column(Modifier.weight(1f)) {
            Text(title, style = MaterialTheme.typography.bodyLarge)
            if (subtitle.isNotBlank()) {
                Text(subtitle, style = MaterialTheme.typography.bodyMedium, color = MaterialTheme.colorScheme.onSurfaceVariant)
            }
        }
        if (trailing.isNotBlank()) {
            Text(trailing, color = MaterialTheme.colorScheme.primary, style = MaterialTheme.typography.titleSmall)
        }
    }
}

@Composable
fun EmptyState(title: String, body: String, action: String, onAction: () -> Unit) {
    Column(
        Modifier.fillMaxWidth().padding(24.dp),
        horizontalAlignment = Alignment.CenterHorizontally,
        verticalArrangement = Arrangement.Center,
    ) {
        NanogramMark(72.dp)
        Spacer(Modifier.height(16.dp))
        Text(title, style = MaterialTheme.typography.titleLarge)
        Spacer(Modifier.height(8.dp))
        Text(body, style = MaterialTheme.typography.bodyLarge, color = MaterialTheme.colorScheme.onSurfaceVariant)
        Spacer(Modifier.height(16.dp))
        Box(
            Modifier
                .fillMaxWidth()
                .height(56.dp)
                .clip(RoundedCornerShape(28.dp))
                .background(MaterialTheme.colorScheme.primary)
                .clickable(onClick = onAction)
                .semantics { contentDescription = action },
            contentAlignment = Alignment.Center,
        ) {
            Text(action, color = MaterialTheme.colorScheme.onPrimary, style = MaterialTheme.typography.labelLarge)
        }
    }
}

fun bubbleShape(outgoing: Boolean, first: Boolean, last: Boolean): RoundedCornerShape {
    val big = 20.dp
    val join = 6.dp
    return if (outgoing) {
        RoundedCornerShape(
            topStart = big,
            topEnd = if (first) big else join,
            bottomEnd = if (last) big else join,
            bottomStart = big,
        )
    } else {
        RoundedCornerShape(
            topStart = if (first) big else join,
            topEnd = big,
            bottomEnd = big,
            bottomStart = if (last) big else join,
        )
    }
}
