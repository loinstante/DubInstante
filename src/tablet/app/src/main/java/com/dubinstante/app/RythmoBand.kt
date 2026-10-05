package com.dubinstante.app

import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.gestures.detectHorizontalDragGestures
import androidx.compose.foundation.gestures.detectTapGestures
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.text.BasicTextField
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.State
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberUpdatedState
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.focus.FocusRequester
import androidx.compose.ui.focus.focusRequester
import androidx.compose.ui.focus.onFocusChanged
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.drawscope.drawIntoCanvas
import androidx.compose.ui.graphics.nativeCanvas
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.platform.LocalDensity
import androidx.compose.ui.platform.LocalSoftwareKeyboardController
import androidx.compose.ui.text.TextRange
import androidx.compose.ui.text.TextStyle
import androidx.compose.ui.text.input.TextFieldValue
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import kotlinx.coroutines.delay

/** Largest index `i` with `this[i] <= x`, or 0. `this` must be sorted. */
private fun FloatArray.indexAtOrBefore(x: Float): Int {
    var lo = 0
    var hi = size - 1
    while (lo < hi) {
        val mid = (lo + hi + 1) ushr 1
        if (this[mid] <= x) lo = mid else hi = mid - 1
    }
    return lo
}

@Composable
fun RythmoBand(
    text: String,
    onTextChanged: (String) -> Unit,
    positionMs: State<Long>,
    speedPixelsPerSecond: Int,
    onSeekRequested: (Long) -> Unit,
    modifier: Modifier = Modifier,
    style: RythmoStyle = RythmoPresets.Dark,
    onSeekFinished: () -> Unit = {}
) {
    val focusRequester = remember { FocusRequester() }
    var isFocused by remember { mutableStateOf(false) }
    val keyboardController = LocalSoftwareKeyboardController.current

    var textFieldValue by remember { mutableStateOf(TextFieldValue(text)) }
    LaunchedEffect(text) {
        if (text != textFieldValue.text) {
            textFieldValue = textFieldValue.copy(text = text)
        }
    }

    val speedState = rememberUpdatedState(speedPixelsPerSecond)
    val onSeekRequestedState = rememberUpdatedState(onSeekRequested)
    val onSeekFinishedState = rememberUpdatedState(onSeekFinished)

    val density = LocalDensity.current
    val textSizePx = with(density) { style.textSizeSp.sp.toPx() }

    val typeface = remember(style.fontFamilyType) {
        when (style.fontFamilyType) {
            FontFamilyType.MONOSPACE -> android.graphics.Typeface.MONOSPACE
            FontFamilyType.SANS_SERIF -> android.graphics.Typeface.SANS_SERIF
            FontFamilyType.SERIF -> android.graphics.Typeface.SERIF
        }
    }

    val paint = remember(style, textSizePx, typeface) {
        android.graphics.Paint().apply {
            color = style.textArgb
            textSize = textSizePx
            isAntiAlias = true
            this.typeface = typeface
        }
    }

    // Prefix sums of glyph advances: offsets[i] = x of char i from the text start.
    val offsets = remember(text, paint) {
        val widths = FloatArray(text.length)
        paint.getTextWidths(text, widths)
        FloatArray(text.length + 1).also { for (i in text.indices) it[i + 1] = it[i] + widths[i] }
    }
    val offsetsState = rememberUpdatedState(offsets)

    var isCursorVisible by remember { mutableStateOf(true) }
    LaunchedEffect(textFieldValue.selection, isFocused) {
        if (isFocused) {
            while (true) {
                isCursorVisible = true
                delay(500)
                isCursorVisible = false
                delay(500)
            }
        } else {
            isCursorVisible = false
        }
    }

    Box(
        modifier = modifier
            .background(style.backgroundColor)
            .pointerInput(Unit) {
                detectTapGestures(
                    onTap = { tapOffset ->
                        focusRequester.requestFocus()
                        keyboardController?.show()

                        val o = offsetsState.value
                        val startX = size.width / 2f - (positionMs.value / 1000f) * speedState.value
                        val relativeX = tapOffset.x - startX
                        var charIndex = o.indexAtOrBefore(relativeX)
                        if (charIndex < o.size - 1 && relativeX - o[charIndex] > (o[charIndex + 1] - o[charIndex]) / 2f) {
                            charIndex++
                        }
                        textFieldValue = textFieldValue.copy(
                            selection = TextRange(charIndex.coerceIn(0, textFieldValue.text.length))
                        )
                    }
                )
            }
            .pointerInput(Unit) {
                detectHorizontalDragGestures(
                    onDragEnd = { onSeekFinishedState.value() },
                    onDragCancel = { onSeekFinishedState.value() },
                    onHorizontalDrag = { change, dragAmount ->
                        change.consume()
                        val deltaMs = -(dragAmount / speedState.value) * 1000f
                        onSeekRequestedState.value(maxOf(0L, positionMs.value + deltaMs.toLong()))
                    }
                )
            }
    ) {
        BasicTextField(
            value = textFieldValue,
            onValueChange = { newValue ->
                textFieldValue = newValue
                if (newValue.text != text) {
                    onTextChanged(newValue.text)
                }
            },
            modifier = Modifier
                .focusRequester(focusRequester)
                .onFocusChanged { isFocused = it.isFocused }
                .size(1.dp)
                .align(Alignment.TopStart),
            textStyle = TextStyle(color = Color.Transparent)
        )

        // positionMs is read here, in the draw phase: frame updates invalidate
        // this Canvas only and never recompose the band or its parents.
        Canvas(modifier = Modifier.fillMaxSize()) {
            val canvasWidth = size.width
            val canvasHeight = size.height
            val centerX = canvasWidth / 2f

            drawLine(
                color = style.textColor.copy(alpha = 0.2f),
                start = Offset(0f, 0f),
                end = Offset(canvasWidth, 0f),
                strokeWidth = 2f
            )
            drawLine(
                color = style.textColor.copy(alpha = 0.2f),
                start = Offset(0f, canvasHeight),
                end = Offset(canvasWidth, canvasHeight),
                strokeWidth = 2f
            )

            val startX = centerX - (positionMs.value / 1000f) * speedPixelsPerSecond

            val fontMetrics = paint.fontMetrics
            val textY = (canvasHeight / 2f) - ((fontMetrics.ascent + fontMetrics.descent) / 2f)

            // Only the on-screen slice of the script is laid out and drawn.
            val pad = textSizePx * 2f
            val first = offsets.indexAtOrBefore(-startX - pad)
            val last = minOf(text.length, offsets.indexAtOrBefore(canvasWidth - startX + pad) + 1)
            if (first < last) {
                drawIntoCanvas { canvas ->
                    canvas.nativeCanvas.drawText(text, first, last, startX + offsets[first], textY, paint)
                }
            }

            if (isFocused && isCursorVisible && textFieldValue.selection.collapsed) {
                val cursorX = startX + offsets[textFieldValue.selection.start.coerceIn(0, text.length)]
                drawLine(
                    color = style.textColor,
                    start = Offset(cursorX, textY + fontMetrics.ascent),
                    end = Offset(cursorX, textY + fontMetrics.descent),
                    strokeWidth = 4f
                )
            }

            drawLine(
                color = style.playheadColor,
                start = Offset(centerX, 0f),
                end = Offset(centerX, canvasHeight),
                strokeWidth = 4f
            )
        }
    }
}
