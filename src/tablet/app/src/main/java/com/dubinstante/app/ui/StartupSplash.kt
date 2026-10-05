package com.dubinstante.app.ui

import androidx.compose.animation.core.Animatable
import androidx.compose.animation.core.FastOutSlowInEasing
import androidx.compose.animation.core.LinearEasing
import androidx.compose.animation.core.animateFloat
import androidx.compose.animation.core.animateFloatAsState
import androidx.compose.animation.core.infiniteRepeatable
import androidx.compose.animation.core.rememberInfiniteTransition
import androidx.compose.animation.core.tween
import androidx.compose.foundation.Canvas
import androidx.compose.foundation.Image
import androidx.compose.foundation.background
import androidx.compose.foundation.layout.BoxWithConstraints
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.LinearProgressIndicator
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.remember
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.graphics.drawscope.drawIntoCanvas
import androidx.compose.ui.graphics.graphicsLayer
import androidx.compose.ui.graphics.nativeCanvas
import androidx.compose.ui.graphics.toArgb
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.platform.LocalDensity
import androidx.compose.ui.res.painterResource
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import com.dubinstante.app.R

private const val BAND_TEXT = "DubInstante"
private val LOGO_SIZE = 160.dp

/**
 * Launch screen: logo intro plus a looping mini rythmo band. On slow devices the
 * caller turns on [showProgress], then [showSlowHint], so a long load reads as loading.
 */
@Composable
fun StartupSplash(
    showProgress: Boolean,
    showSlowHint: Boolean,
    modifier: Modifier = Modifier
) {
    val intro = remember { Animatable(0f) }
    LaunchedEffect(Unit) {
        intro.animateTo(1f, tween(450, easing = FastOutSlowInEasing))
    }

    BoxWithConstraints(
        modifier = modifier
            .fillMaxSize()
            .background(MaterialTheme.colorScheme.background)
            // Swallow touches so the studio composing underneath cannot be tapped.
            .pointerInput(Unit) {
                awaitPointerEventScope {
                    while (true) awaitPointerEvent().changes.forEach { it.consume() }
                }
            }
    ) {
        // Same size and place as the system splash icon (res/drawable/splash_logo.xml),
        // so the hand-over from the system window is seamless: the logo never fades.
        Image(
            painter = painterResource(id = R.drawable.logo),
            contentDescription = "DubInstante",
            modifier = Modifier
                .align(Alignment.Center)
                .size(LOGO_SIZE)
        )

        Column(
            horizontalAlignment = Alignment.CenterHorizontally,
            // Animated values are read in the layer block: no recomposition per frame.
            modifier = Modifier
                .align(Alignment.TopCenter)
                .padding(top = maxHeight / 2 + LOGO_SIZE / 2 + 20.dp)
                .graphicsLayer {
                    alpha = intro.value
                    translationY = (1f - intro.value) * 12.dp.toPx()
                }
        ) {
            Text(
                text = "DubInstante Studio",
                fontSize = 22.sp,
                fontWeight = FontWeight.Bold,
                color = MaterialTheme.colorScheme.onBackground
            )
            Spacer(Modifier.height(16.dp))
            MiniRythmoBand()

            val progressAlpha by animateFloatAsState(if (showProgress) 1f else 0f, tween(300), label = "progress")
            val hintAlpha by animateFloatAsState(if (showSlowHint) 1f else 0f, tween(300), label = "hint")
            Spacer(Modifier.height(24.dp))
            LinearProgressIndicator(
                modifier = Modifier
                    .width(220.dp)
                    .graphicsLayer { alpha = progressAlpha },
                trackColor = MaterialTheme.colorScheme.surfaceVariant
            )
            Spacer(Modifier.height(12.dp))
            Text(
                text = "Loading studio…",
                fontSize = 13.sp,
                color = MaterialTheme.colorScheme.onSurfaceVariant,
                modifier = Modifier.graphicsLayer { alpha = progressAlpha }
            )
            Spacer(Modifier.height(4.dp))
            Text(
                text = "The first launch can take longer on some devices",
                fontSize = 12.sp,
                color = MaterialTheme.colorScheme.onSurfaceVariant,
                modifier = Modifier.graphicsLayer { alpha = hintAlpha }
            )
        }
    }
}

@Composable
private fun MiniRythmoBand() {
    val phase by rememberInfiniteTransition(label = "band").animateFloat(
        initialValue = 0f,
        targetValue = 1f,
        animationSpec = infiniteRepeatable(tween(1800, easing = LinearEasing)),
        label = "bandPhase"
    )
    val textColor = MaterialTheme.colorScheme.onSurface
    val playheadColor = MaterialTheme.colorScheme.primary
    val textSizePx = with(LocalDensity.current) { 20.sp.toPx() }
    val paint = remember(textColor, textSizePx) {
        android.graphics.Paint().apply {
            color = textColor.toArgb()
            textSize = textSizePx
            isAntiAlias = true
            typeface = android.graphics.Typeface.MONOSPACE
        }
    }
    val textWidth = remember(paint) { paint.measureText(BAND_TEXT) }

    Canvas(
        modifier = Modifier
            .size(width = 280.dp, height = 44.dp)
            .clip(RoundedCornerShape(8.dp))
            .background(MaterialTheme.colorScheme.surface)
    ) {
        // Text enters from the right edge and leaves past the left one, like the real band.
        val x = size.width - phase * (size.width + textWidth)
        val metrics = paint.fontMetrics
        val y = size.height / 2f - (metrics.ascent + metrics.descent) / 2f
        drawIntoCanvas { it.nativeCanvas.drawText(BAND_TEXT, x, y, paint) }
        drawLine(
            color = playheadColor,
            start = Offset(size.width / 2f, 0f),
            end = Offset(size.width / 2f, size.height),
            strokeWidth = 3.dp.toPx()
        )
    }
}
