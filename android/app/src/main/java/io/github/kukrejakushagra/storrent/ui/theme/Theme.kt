/*
 * sTorrent for Android, a minimal BitTorrent client.
 * Copyright (C) 2026  sTorrent contributors
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
 */

package io.github.kukrejakushagra.storrent.ui.theme

import androidx.compose.foundation.isSystemInDarkTheme
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.ColorScheme
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Shapes
import androidx.compose.material3.Typography
import androidx.compose.material3.darkColorScheme
import androidx.compose.material3.lightColorScheme
import androidx.compose.runtime.Composable
import androidx.compose.runtime.CompositionLocalProvider
import androidx.compose.runtime.Immutable
import androidx.compose.runtime.staticCompositionLocalOf
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.TextStyle
import androidx.compose.ui.text.font.Font
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import io.github.kukrejakushagra.storrent.R
import io.github.kukrejakushagra.storrent.ThemeChoice

// The sTorrent look on Android. The colours are the desktop tokens (src/gui/minimal/minimaltheme.cpp,
// prototype/BUILD_PROMPT.md section 6) so both apps look like one product: "Graphite + blue", zinc neutrals
// with black or white primary buttons, and `brand` is the blue for downloads, selection and the "+" button.

@Immutable
data class StorrentColors(
    val background: Color,
    val foreground: Color,
    val primary: Color,
    val primaryForeground: Color,
    val secondary: Color,
    val mutedForeground: Color,
    val accent: Color,
    val border: Color,
    val ring: Color,
    val brand: Color,
    val brandForeground: Color,
    val brandSoft: Color,
    val success: Color,
    val warning: Color,
    val warningSoft: Color,
    val destructive: Color,
    val destructiveForeground: Color,
    val destructiveText: Color,
    val destructiveSoft: Color,
    val isDark: Boolean,
    /** Downloading progress runs from the first to the last colour. Empty draws `brand` flat (sepia). */
    val downloadGradient: List<Color> = emptyList(),
)

val LightColors = StorrentColors(
    background = Color(0xffffffff),
    foreground = Color(0xff09090b),
    primary = Color(0xff18181b),
    primaryForeground = Color(0xfffafafa),
    secondary = Color(0xfff4f4f5),
    mutedForeground = Color(0xff63636b),
    accent = Color(0xfff4f4f5),
    border = Color(0xffe4e4e7),
    ring = Color(0xff0369a1),
    brand = Color(0xff0369a1),
    brandForeground = Color(0xffffffff),
    brandSoft = Color(0xffe0f2fe),
    success = Color(0xff15803d),
    warning = Color(0xffaa5409),
    warningSoft = Color(0xfffef3dc),
    destructive = Color(0xffca2121),
    destructiveForeground = Color(0xfffafafa),
    destructiveText = Color(0xffca2121),
    destructiveSoft = Color(0xfffee1e1),
    isDark = false,
    downloadGradient = listOf(Color(0xff0b8bd0), Color(0xff035a8a)),
)

val DarkColors = StorrentColors(
    background = Color(0xff09090b),
    foreground = Color(0xfffafafa),
    primary = Color(0xfffafafa),
    primaryForeground = Color(0xff18181b),
    secondary = Color(0xff222226),
    mutedForeground = Color(0xffa1a1aa),
    accent = Color(0xff222226),
    border = Color(0xff2a2a2e),
    ring = Color(0xff38bdf8),
    brand = Color(0xff38bdf8),
    brandForeground = Color(0xff04131d),
    brandSoft = Color(0xff0b2a3c),
    success = Color(0xff4ade80),
    warning = Color(0xfff6ae31),
    warningSoft = Color(0xff342514),
    destructive = Color(0xffbb2b2b),
    destructiveForeground = Color(0xfffafafa),
    destructiveText = Color(0xfff87272),
    destructiveSoft = Color(0xff391818),
    isDark = true,
    downloadGradient = listOf(Color(0xff38bdf8), Color(0xff7dd3fc)),
)

val SepiaColors = StorrentColors(
    background = Color(0xfff5ecd9),
    foreground = Color(0xff33261a),
    primary = Color(0xff33261a),
    primaryForeground = Color(0xfffbf4e4),
    secondary = Color(0xffebdfc6),
    mutedForeground = Color(0xff6b5840),
    accent = Color(0xffebdfc6),
    border = Color(0xffdccdb0),
    ring = Color(0xff1d6688),
    brand = Color(0xff1d6688),
    brandForeground = Color(0xffffffff),
    brandSoft = Color(0xffd9e4df),
    success = Color(0xff2d6a3e),
    warning = Color(0xff8f4406),
    warningSoft = Color(0xfff6e0ae),
    destructive = Color(0xffb3261e),
    destructiveForeground = Color(0xfffff8ee),
    destructiveText = Color(0xffa8201a),
    destructiveSoft = Color(0xfff3d3c4),
    isDark = false,
)

val Geist = FontFamily(
    Font(R.font.geist_regular, FontWeight.Normal),
    Font(R.font.geist_medium, FontWeight.Medium),
    Font(R.font.geist_semibold, FontWeight.SemiBold),
)

val GeistMono = FontFamily(Font(R.font.geist_mono_regular, FontWeight.Normal))

/** Text styles. Body 14 sp, secondary lines 12 sp, titles 16 sp semibold, as on the desktop. */
@Immutable
data class StorrentType(
    val body: TextStyle,
    val bodyMedium: TextStyle,
    val small: TextStyle,
    val title: TextStyle,
    val heading: TextStyle,
    val mono: TextStyle,
)

val DefaultType = StorrentType(
    body = TextStyle(fontFamily = Geist, fontSize = 14.sp, lineHeight = 20.sp),
    bodyMedium = TextStyle(fontFamily = Geist, fontSize = 14.sp, lineHeight = 20.sp, fontWeight = FontWeight.Medium),
    small = TextStyle(fontFamily = Geist, fontSize = 12.sp, lineHeight = 16.sp),
    title = TextStyle(fontFamily = Geist, fontSize = 16.sp, lineHeight = 22.sp, fontWeight = FontWeight.SemiBold),
    heading = TextStyle(fontFamily = Geist, fontSize = 22.sp, lineHeight = 28.sp, fontWeight = FontWeight.SemiBold),
    mono = TextStyle(fontFamily = GeistMono, fontSize = 12.sp, lineHeight = 16.sp),
)

/** Spacing steps 4, 8, 12, 16, 20 and the corner radii of the desktop. */
object Spacing {
    val xs = 4.dp
    val sm = 8.dp
    val md = 12.dp
    val lg = 16.dp
    val xl = 20.dp
}

object Radius {
    val card = 18.dp
    val pane = 24.dp
    val row = 10.dp
}

val LocalStorrentColors = staticCompositionLocalOf { LightColors }
val LocalStorrentType = staticCompositionLocalOf { DefaultType }

/** Short access in composables: `StorrentTheme.colors.brand`, `StorrentTheme.type.small`. */
object StorrentTheme {
    val colors: StorrentColors
        @Composable get() = LocalStorrentColors.current

    val type: StorrentType
        @Composable get() = LocalStorrentType.current
}

@Composable
fun colorsFor(choice: ThemeChoice): StorrentColors = when (choice) {
    ThemeChoice.System -> if (isSystemInDarkTheme()) DarkColors else LightColors
    ThemeChoice.Light -> LightColors
    ThemeChoice.Dark -> DarkColors
    ThemeChoice.Sepia -> SepiaColors
}

private fun materialScheme(colors: StorrentColors): ColorScheme {
    val base = if (colors.isDark) darkColorScheme() else lightColorScheme()
    return base.copy(
        primary = colors.brand,
        onPrimary = colors.brandForeground,
        primaryContainer = colors.brandSoft,
        onPrimaryContainer = colors.foreground,
        secondary = colors.primary,
        onSecondary = colors.primaryForeground,
        secondaryContainer = colors.secondary,
        onSecondaryContainer = colors.foreground,
        background = colors.background,
        onBackground = colors.foreground,
        surface = colors.background,
        onSurface = colors.foreground,
        surfaceVariant = colors.secondary,
        onSurfaceVariant = colors.mutedForeground,
        surfaceContainerLowest = colors.background,
        surfaceContainerLow = colors.background,
        surfaceContainer = colors.background,
        surfaceContainerHigh = colors.background,
        surfaceContainerHighest = colors.secondary,
        outline = colors.border,
        outlineVariant = colors.border,
        error = colors.destructive,
        onError = colors.destructiveForeground,
        errorContainer = colors.destructiveSoft,
        onErrorContainer = colors.destructiveText,
    )
}

private fun materialTypography(type: StorrentType): Typography {
    val base = Typography()
    return base.copy(
        bodyLarge = type.body,
        bodyMedium = type.body,
        bodySmall = type.small,
        labelLarge = type.bodyMedium,
        labelMedium = type.small,
        labelSmall = type.small,
        titleMedium = type.title,
        titleLarge = type.heading,
        titleSmall = type.bodyMedium,
        headlineSmall = type.heading,
    )
}

@Composable
fun StorrentTheme(choice: ThemeChoice, content: @Composable () -> Unit) {
    StorrentTheme(colors = colorsFor(choice), content = content)
}

@Composable
fun StorrentTheme(colors: StorrentColors, content: @Composable () -> Unit) {
    CompositionLocalProvider(
        LocalStorrentColors provides colors,
        LocalStorrentType provides DefaultType,
    ) {
        MaterialTheme(
            colorScheme = materialScheme(colors),
            typography = materialTypography(DefaultType),
            shapes = Shapes(
                small = RoundedCornerShape(Radius.row),
                medium = RoundedCornerShape(Radius.card),
                large = RoundedCornerShape(Radius.pane),
                extraLarge = RoundedCornerShape(Radius.pane),
            ),
            content = content,
        )
    }
}
