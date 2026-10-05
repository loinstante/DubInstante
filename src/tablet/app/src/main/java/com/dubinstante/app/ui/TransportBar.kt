package com.dubinstante.app.ui

import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.filled.Forward5
import androidx.compose.material.icons.filled.Pause
import androidx.compose.material.icons.filled.PlayArrow
import androidx.compose.material.icons.filled.Replay5
import androidx.compose.material.icons.filled.SkipPrevious
import androidx.compose.material3.FilledIconButton
import androidx.compose.material3.Icon
import androidx.compose.material3.IconButton
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Slider
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.State
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import java.util.Locale

private const val STEP_MS = 5000L

@Composable
fun TransportBar(
    positionMs: State<Long>,
    totalDurationMs: Long,
    isPlaying: Boolean,
    hasVideo: Boolean,
    isRecording: Boolean,
    onJumpStart: () -> Unit,
    onStep: (deltaMs: Long) -> Unit,
    onTogglePlay: () -> Unit,
    onScrub: (Long) -> Unit,
    onScrubEnd: () -> Unit,
    modifier: Modifier = Modifier
) {
    val controlsEnabled = hasVideo && !isRecording
    Row(
        modifier = modifier
            .fillMaxSize()
            .padding(horizontal = 16.dp),
        verticalAlignment = Alignment.CenterVertically
    ) {
        IconButton(onClick = onJumpStart, enabled = controlsEnabled) {
            Icon(Icons.Filled.SkipPrevious, contentDescription = "Jump to start")
        }
        IconButton(onClick = { onStep(-STEP_MS) }, enabled = controlsEnabled) {
            Icon(Icons.Filled.Replay5, contentDescription = "Back 5 seconds")
        }
        FilledIconButton(
            onClick = onTogglePlay,
            enabled = controlsEnabled,
            modifier = Modifier.size(42.dp)
        ) {
            Icon(
                if (isPlaying) Icons.Filled.Pause else Icons.Filled.PlayArrow,
                contentDescription = if (isPlaying) "Pause" else "Play"
            )
        }
        IconButton(onClick = { onStep(STEP_MS) }, enabled = controlsEnabled) {
            Icon(Icons.Filled.Forward5, contentDescription = "Forward 5 seconds")
        }

        Spacer(Modifier.width(12.dp))
        Timecode(positionMs, totalDurationMs)
        Spacer(Modifier.width(12.dp))
        ScrubSlider(
            positionMs = positionMs,
            totalDurationMs = totalDurationMs,
            enabled = controlsEnabled,
            onScrub = onScrub,
            onScrubEnd = onScrubEnd,
            modifier = Modifier.weight(1f)
        )
    }
}

// Split out so the per-frame position only recomposes these two leaves.
@Composable
private fun Timecode(positionMs: State<Long>, totalDurationMs: Long) {
    Text(
        text = "${formatTimecode(positionMs.value)} / ${formatTimecode(totalDurationMs)}",
        fontSize = 13.sp,
        fontWeight = FontWeight.SemiBold,
        fontFamily = FontFamily.Monospace,
        color = MaterialTheme.colorScheme.onSurface
    )
}

@Composable
private fun ScrubSlider(
    positionMs: State<Long>,
    totalDurationMs: Long,
    enabled: Boolean,
    onScrub: (Long) -> Unit,
    onScrubEnd: () -> Unit,
    modifier: Modifier = Modifier
) {
    Slider(
        value = if (totalDurationMs > 0) positionMs.value.toFloat() / totalDurationMs else 0f,
        onValueChange = { ratio -> onScrub((ratio * totalDurationMs).toLong()) },
        onValueChangeFinished = onScrubEnd,
        enabled = enabled,
        modifier = modifier
    )
}

private fun formatTimecode(ms: Long): String {
    val totalSeconds = ms / 1000
    return String.format(Locale.US, "%02d:%02d.%03d", totalSeconds / 60, totalSeconds % 60, ms % 1000)
}
