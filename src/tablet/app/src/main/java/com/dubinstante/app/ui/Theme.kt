package com.dubinstante.app.ui

import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.darkColorScheme
import androidx.compose.runtime.Composable
import androidx.compose.ui.graphics.Color

// Tokens mirrored by hand from resources/style_dark.qss (desktop).
object BrandColors {
    val Success = Color(0xFF12C582)
    val OnSuccess = Color(0xFF0B0B0B)
}

private val DubInstanteColors = darkColorScheme(
    primary = Color(0xFFB65A5F),
    onPrimary = Color.White,
    primaryContainer = Color(0xFF9B4A4F),
    onPrimaryContainer = Color.White,
    secondary = Color(0xFFB3B1AC),
    onSecondary = Color(0xFF1B1B1B),
    tertiary = Color(0xFFF3A400),
    onTertiary = Color(0xFF1B1B1B),
    background = Color(0xFF1B1B1B),
    onBackground = Color(0xFFE8E6E1),
    surface = Color(0xFF242424),
    onSurface = Color(0xFFE8E6E1),
    surfaceVariant = Color(0xFF2D2D2D),
    onSurfaceVariant = Color(0xFF979590),
    surfaceContainerHighest = Color(0xFF2D2D2D),
    outline = Color(0xFF434343),
    outlineVariant = Color(0xFF2F2F2F),
    error = Color(0xFFFF6A4D),
    onError = Color(0xFF1B1B1B),
    errorContainer = Color(0xFF2C1A16),
    onErrorContainer = Color(0xFFFF6A4D)
)

@Composable
fun DubInstanteTheme(content: @Composable () -> Unit) {
    MaterialTheme(colorScheme = DubInstanteColors, content = content)
}
