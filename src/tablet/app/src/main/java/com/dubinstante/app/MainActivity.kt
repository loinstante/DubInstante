package com.dubinstante.app

import android.Manifest
import android.content.pm.PackageManager
import android.net.Uri
import android.os.Bundle
import android.widget.Toast
import androidx.activity.ComponentActivity
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.compose.setContent
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.animation.AnimatedVisibility
import androidx.compose.animation.EnterTransition
import androidx.compose.animation.core.tween
import androidx.compose.animation.fadeOut
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import androidx.core.content.ContextCompat
import androidx.core.splashscreen.SplashScreen.Companion.installSplashScreen
import androidx.lifecycle.viewmodel.compose.viewModel
import androidx.media3.common.AudioAttributes
import androidx.media3.common.C
import androidx.media3.common.MediaItem
import androidx.media3.common.Player
import androidx.media3.exoplayer.ExoPlayer
import androidx.media3.exoplayer.SeekParameters
import com.dubinstante.app.ui.DubInstanteTheme
import com.dubinstante.app.ui.SingleTrackPanel
import com.dubinstante.app.ui.StartupSplash
import com.dubinstante.app.ui.StudioHeader
import com.dubinstante.app.ui.StyleCustomizationDialog
import com.dubinstante.app.ui.TransportBar
import java.io.File
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.delay
import kotlinx.coroutines.launch
import kotlinx.coroutines.withContext

class MainActivity : ComponentActivity() {

    override fun onCreate(savedInstanceState: Bundle?) {
        installSplashScreen()
        super.onCreate(savedInstanceState)

        setContent {
            DubInstanteTheme {
                Surface(
                    modifier = Modifier.fillMaxSize(),
                    color = MaterialTheme.colorScheme.background
                ) {
                    AppRoot()
                }
            }
        }
    }
}

private const val SPLASH_MIN_MS = 900L
private const val SPLASH_PROGRESS_AFTER_MS = 1200L
private const val SPLASH_SLOW_HINT_AFTER_MS = 6000L

/**
 * Shows the animated splash from the very first frame, then builds the studio
 * underneath it and fades the splash out once the studio has drawn.
 */
@Composable
private fun AppRoot() {
    var composeStudio by remember { mutableStateOf(false) }
    var studioReady by remember { mutableStateOf(false) }
    var minTimeElapsed by remember { mutableStateOf(false) }
    var showProgress by remember { mutableStateOf(false) }
    var showSlowHint by remember { mutableStateOf(false) }

    LaunchedEffect(Unit) {
        withFrameNanos { }
        withContext(Dispatchers.Default) { NativeBridge.preload() }
        composeStudio = true
    }
    LaunchedEffect(Unit) {
        delay(SPLASH_MIN_MS)
        minTimeElapsed = true
        delay(SPLASH_PROGRESS_AFTER_MS - SPLASH_MIN_MS)
        showProgress = true
        delay(SPLASH_SLOW_HINT_AFTER_MS - SPLASH_PROGRESS_AFTER_MS)
        showSlowHint = true
    }

    Box(modifier = Modifier.fillMaxSize()) {
        if (composeStudio) {
            TabletStudioScreen(onReady = { studioReady = true })
        }
        AnimatedVisibility(
            visible = !(studioReady && minTimeElapsed),
            enter = EnterTransition.None,
            exit = fadeOut(tween(300))
        ) {
            StartupSplash(showProgress = showProgress, showSlowHint = showSlowHint)
        }
    }
}

@Composable
fun TabletStudioScreen(onReady: () -> Unit = {}) {
    val onReadyState by rememberUpdatedState(onReady)
    LaunchedEffect(Unit) {
        withFrameNanos { }
        onReadyState()
    }

    val context = LocalContext.current
    val playbackViewModel: PlaybackViewModel = viewModel()
    val coroutineScope = rememberCoroutineScope()

    var selectedVideoUri by remember { mutableStateOf<String?>(null) }
    var selectedVideoName by remember { mutableStateOf<String?>(null) }
    var volume by remember { mutableFloatStateOf(1.0f) }
    var micVolume by remember { mutableFloatStateOf(1.0f) }
    var totalDurationMs by remember { mutableLongStateOf(0L) }
    var isPlaying by remember { mutableStateOf(false) }

    val rythmoText by playbackViewModel.rythmoText.collectAsState()
    val rythmoSpeed by playbackViewModel.rythmoSpeed.collectAsState()
    val rythmoStyle by playbackViewModel.rythmoStyle.collectAsState()
    val currentTakePath by playbackViewModel.currentTakePath.collectAsState()
    val takeDurationMs by playbackViewModel.takeDurationMs.collectAsState()
    val isAuditionPlaying by playbackViewModel.isAuditionPlaying.collectAsState()
    // Never read `.value` of this during composition: it changes every frame and
    // would recompose the whole screen. Leaves read it (draw phase / small composables).
    val positionMs = playbackViewModel.currentPositionMs.collectAsState()

    var showStyleDialog by remember { mutableStateOf(false) }

    val audioRecorder = remember { AndroidAudioRecorder(context) }
    val exportService = remember { AndroidExportService(context) }
    var isRecording by remember { mutableStateOf(false) }
    var isExporting by remember { mutableStateOf(false) }
    var exportProgress by remember { mutableIntStateOf(0) }

    val exoPlayer = remember {
        val audioAttributes = AudioAttributes.Builder()
            .setUsage(C.USAGE_MEDIA)
            .setContentType(C.AUDIO_CONTENT_TYPE_MOVIE)
            .build()

        ExoPlayer.Builder(context).build().apply {
            setAudioAttributes(audioAttributes, false)
            playWhenReady = false
        }
    }

    val takeAudioPlayer = remember {
        ExoPlayer.Builder(context).build().apply {
            playWhenReady = false
        }
    }

    // Slider / band drags fire dozens of seeks per second: apply at most one per 50 ms.
    val seekCoalescer = remember {
        SeekCoalescer(coroutineScope) { ms ->
            exoPlayer.seekTo(ms)
            if (playbackViewModel.isAuditionPlaying.value) takeAudioPlayer.seekTo(ms)
        }
    }
    val seekTo: (Long) -> Unit = { ms ->
        exoPlayer.setSeekParameters(SeekParameters.EXACT)
        playbackViewModel.updatePosition(ms)
        seekCoalescer.flush(ms)
    }
    val scrubTo: (Long) -> Unit = { ms ->
        exoPlayer.setSeekParameters(SeekParameters.CLOSEST_SYNC)
        playbackViewModel.updatePosition(ms)
        seekCoalescer.request(ms)
    }
    val scrubEnd: () -> Unit = { seekTo(playbackViewModel.currentPositionMs.value) }

    LaunchedEffect(volume) {
        exoPlayer.volume = volume
        playbackViewModel.setVolume(volume)
    }
    LaunchedEffect(micVolume) {
        takeAudioPlayer.volume = micVolume.coerceIn(0f, 1f)
    }

    val saveVideoLauncher = rememberLauncherForActivityResult(
        contract = ActivityResultContracts.CreateDocument("video/mp4")
    ) { uri: Uri? ->
        if (uri != null && selectedVideoUri != null && currentTakePath != null) {
            isExporting = true
            exportProgress = 0
            coroutineScope.launch {
                exportService.exportVideo(
                    sourceVideoUri = Uri.parse(selectedVideoUri),
                    recordedAudioPath = currentTakePath!!,
                    targetUri = uri,
                    mediaVolume = volume,
                    micVolume = micVolume,
                    recordDurationMs = takeDurationMs,
                    exportFullVideo = true,
                    onProgress = { progress -> exportProgress = progress },
                    onComplete = { success, msg, _ ->
                        isExporting = false
                        coroutineScope.launch(Dispatchers.Main) {
                            if (success) {
                                Toast.makeText(context, "Export completed successfully!", Toast.LENGTH_LONG).show()
                            } else {
                                Toast.makeText(context, "Export Failed: $msg", Toast.LENGTH_LONG).show()
                            }
                        }
                    }
                )
            }
        }
    }
    val launchExport = {
        saveVideoLauncher.launch("dubinstante_export_${System.currentTimeMillis()}.mp4")
    }

    val handleStopRecording = {
        if (isRecording) {
            exoPlayer.pause()
            val duration = audioRecorder.stopRecording()
            isRecording = false

            val audioPath = audioRecorder.outputFile?.absolutePath
            if (audioPath != null && File(audioPath).exists() && File(audioPath).length() > 0) {
                playbackViewModel.setTake(audioPath, duration)
                Toast.makeText(context, "Take recorded (${duration / 1000}s). Ready to audition or export!", Toast.LENGTH_SHORT).show()
            } else {
                Toast.makeText(context, "Recording was too short or empty.", Toast.LENGTH_SHORT).show()
            }
        }
    }
    val handleStopRecordingState by rememberUpdatedState(handleStopRecording)

    DisposableEffect(exoPlayer) {
        val listener = object : Player.Listener {
            override fun onPlaybackStateChanged(playbackState: Int) {
                if (playbackState == Player.STATE_ENDED) {
                    if (isRecording) {
                        handleStopRecordingState()
                    }
                    if (isAuditionPlaying) {
                        takeAudioPlayer.pause()
                        takeAudioPlayer.seekTo(0)
                        exoPlayer.seekTo(0)
                        playbackViewModel.setAuditionPlaying(false)
                    }
                }
                totalDurationMs = exoPlayer.duration.coerceAtLeast(0L)
            }

            override fun onIsPlayingChanged(playing: Boolean) {
                isPlaying = playing
                if (!playing) playbackViewModel.updatePosition(exoPlayer.currentPosition)
            }
        }
        exoPlayer.addListener(listener)
        onDispose {
            exoPlayer.removeListener(listener)
            exoPlayer.release()
            takeAudioPlayer.release()
        }
    }

    // One position update per display frame, only while playing (follows the panel's refresh rate).
    LaunchedEffect(exoPlayer, isPlaying) {
        if (!isPlaying) return@LaunchedEffect
        while (true) {
            withFrameNanos { }
            playbackViewModel.updatePosition(exoPlayer.currentPosition)
        }
    }

    val startRecording = {
        if (isAuditionPlaying) {
            takeAudioPlayer.pause()
            playbackViewModel.setAuditionPlaying(false)
        }
        seekTo(0L)
        if (audioRecorder.startRecording()) {
            exoPlayer.play()
            isRecording = true
        }
    }

    val micPermissionLauncher = rememberLauncherForActivityResult(
        contract = ActivityResultContracts.RequestPermission()
    ) { isGranted ->
        if (isGranted) {
            startRecording()
        } else {
            Toast.makeText(context, "Microphone permission is required for dubbing", Toast.LENGTH_SHORT).show()
        }
    }

    val handleAuditionToggle: () -> Unit = {
        if (isAuditionPlaying) {
            exoPlayer.pause()
            takeAudioPlayer.pause()
            playbackViewModel.setAuditionPlaying(false)
        } else {
            currentTakePath?.let { path ->
                takeAudioPlayer.setMediaItem(MediaItem.fromUri(Uri.fromFile(File(path))))
                takeAudioPlayer.prepare()
                takeAudioPlayer.seekTo(0)
                seekTo(0L)
                exoPlayer.play()
                takeAudioPlayer.play()
                playbackViewModel.setAuditionPlaying(true)
            }
        }
    }

    val videoPickerLauncher = rememberLauncherForActivityResult(
        contract = object : ActivityResultContracts.OpenDocument() {
            override fun createIntent(context: android.content.Context, input: Array<String>): android.content.Intent {
                return super.createIntent(context, input).apply {
                    type = "video/*"
                    putExtra(
                        android.content.Intent.EXTRA_MIME_TYPES,
                        arrayOf("video/mp4", "video/x-matroska", "video/webm", "video/quicktime")
                    )
                    addCategory(android.content.Intent.CATEGORY_OPENABLE)
                }
            }
        }
    ) { uri: Uri? ->
        uri?.let {
            selectedVideoUri = it.toString()
            selectedVideoName = it.lastPathSegment?.substringAfterLast('/') ?: "Video Loaded"

            playbackViewModel.openVideo(it.toString())
            playbackViewModel.clearTake()
            takeAudioPlayer.stop()
            takeAudioPlayer.clearMediaItems()

            exoPlayer.setMediaItem(MediaItem.fromUri(uri))
            exoPlayer.prepare()
            seekTo(0L)
        }
    }
    val openVideo = { videoPickerLauncher.launch(arrayOf("video/*")) }

    Column(
        modifier = Modifier
            .fillMaxSize()
            .background(MaterialTheme.colorScheme.background)
    ) {
        StudioHeader(
            videoName = selectedVideoName,
            canExport = currentTakePath != null && !isRecording && !isExporting,
            onOpenVideo = openVideo,
            onOpenStyle = { showStyleDialog = true },
            onExport = launchExport
        )

        Row(
            modifier = Modifier
                .fillMaxSize()
                .padding(12.dp)
        ) {
            Column(
                modifier = Modifier
                    .weight(1f)
                    .fillMaxHeight(),
                verticalArrangement = Arrangement.spacedBy(10.dp)
            ) {
                Box(
                    modifier = Modifier
                        .fillMaxWidth()
                        .weight(1f)
                        .clip(RoundedCornerShape(12.dp))
                        .background(Color.Black)
                        .border(1.dp, MaterialTheme.colorScheme.outlineVariant, RoundedCornerShape(12.dp)),
                    contentAlignment = Alignment.Center
                ) {
                    if (selectedVideoUri != null) {
                        VideoPlayer(
                            exoPlayer = exoPlayer,
                            modifier = Modifier.fillMaxSize()
                        )
                    } else {
                        Column(
                            horizontalAlignment = Alignment.CenterHorizontally,
                            verticalArrangement = Arrangement.Center
                        ) {
                            Text(
                                text = "No Video Loaded",
                                fontSize = 18.sp,
                                fontWeight = FontWeight.Medium,
                                color = MaterialTheme.colorScheme.onSurfaceVariant
                            )
                            Spacer(modifier = Modifier.height(8.dp))
                            Button(
                                onClick = openVideo,
                                shape = RoundedCornerShape(8.dp)
                            ) {
                                Text("Open Video to Begin")
                            }
                        }
                    }
                }

                Card(
                    modifier = Modifier
                        .fillMaxWidth()
                        .height(110.dp),
                    shape = RoundedCornerShape(10.dp),
                    colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surface)
                ) {
                    RythmoBand(
                        text = rythmoText,
                        onTextChanged = playbackViewModel::setRythmoText,
                        positionMs = positionMs,
                        speedPixelsPerSecond = rythmoSpeed.toInt(),
                        onSeekRequested = scrubTo,
                        onSeekFinished = scrubEnd,
                        style = rythmoStyle,
                        modifier = Modifier.fillMaxSize()
                    )
                }

                Card(
                    modifier = Modifier
                        .fillMaxWidth()
                        .height(60.dp),
                    shape = RoundedCornerShape(10.dp),
                    colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surface)
                ) {
                    TransportBar(
                        positionMs = positionMs,
                        totalDurationMs = totalDurationMs,
                        isPlaying = isPlaying,
                        hasVideo = selectedVideoUri != null,
                        isRecording = isRecording,
                        onJumpStart = { seekTo(0L) },
                        onStep = { delta ->
                            seekTo((positionMs.value + delta).coerceIn(0L, totalDurationMs))
                        },
                        onTogglePlay = {
                            if (isPlaying) {
                                exoPlayer.pause()
                                if (isAuditionPlaying) takeAudioPlayer.pause()
                            } else {
                                exoPlayer.play()
                                if (isAuditionPlaying) takeAudioPlayer.play()
                            }
                        },
                        onScrub = scrubTo,
                        onScrubEnd = scrubEnd
                    )
                }
            }

            SingleTrackPanel(
                isRecording = isRecording,
                onRecordToggle = {
                    if (isRecording) {
                        handleStopRecording()
                    } else if (ContextCompat.checkSelfPermission(context, Manifest.permission.RECORD_AUDIO) == PackageManager.PERMISSION_GRANTED) {
                        startRecording()
                    } else {
                        micPermissionLauncher.launch(Manifest.permission.RECORD_AUDIO)
                    }
                },
                hasTake = currentTakePath != null,
                takeDurationMs = takeDurationMs,
                isAuditionPlaying = isAuditionPlaying,
                onAuditionToggle = handleAuditionToggle,
                onClearTake = {
                    takeAudioPlayer.stop()
                    playbackViewModel.clearTake()
                    Toast.makeText(context, "Take discarded.", Toast.LENGTH_SHORT).show()
                },
                onExportClick = launchExport,
                volume = volume,
                onVolumeChange = { volume = it },
                micVolume = micVolume,
                onMicVolumeChange = { micVolume = it },
                rythmoSpeed = rythmoSpeed,
                onSpeedChange = playbackViewModel::setRythmoSpeed,
                hasVideoLoaded = selectedVideoUri != null,
                modifier = Modifier.width(360.dp)
            )
        }
    }

    if (showStyleDialog) {
        StyleCustomizationDialog(
            initialStyle = rythmoStyle,
            onDismissRequest = { showStyleDialog = false },
            onSaveStyle = { newStyle ->
                playbackViewModel.setRythmoStyle(newStyle)
                showStyleDialog = false
            }
        )
    }

    if (isExporting) {
        Box(
            modifier = Modifier
                .fillMaxSize()
                .background(Color.Black.copy(alpha = 0.75f)),
            contentAlignment = Alignment.Center
        ) {
            Card(
                shape = RoundedCornerShape(16.dp),
                colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surface),
                modifier = Modifier.padding(24.dp)
            ) {
                Column(
                    horizontalAlignment = Alignment.CenterHorizontally,
                    modifier = Modifier.padding(32.dp)
                ) {
                    CircularProgressIndicator(
                        progress = { exportProgress / 100f },
                        modifier = Modifier.size(64.dp),
                        strokeWidth = 6.dp
                    )
                    Spacer(modifier = Modifier.height(20.dp))
                    Text(
                        text = "Exporting Dubbed Video...",
                        fontSize = 18.sp,
                        fontWeight = FontWeight.Bold,
                        color = MaterialTheme.colorScheme.onSurface
                    )
                    Spacer(modifier = Modifier.height(6.dp))
                    Text(
                        text = "$exportProgress%",
                        fontSize = 15.sp,
                        fontWeight = FontWeight.SemiBold,
                        color = MaterialTheme.colorScheme.primary
                    )
                    Spacer(modifier = Modifier.height(10.dp))
                    Text(
                        text = "Mixing original video and microphone take with FFmpeg",
                        fontSize = 12.sp,
                        color = MaterialTheme.colorScheme.onSurfaceVariant
                    )
                }
            }
        }
    }
}
