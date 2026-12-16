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

package io.github.kukrejakushagra.storrent.ui.settings

import androidx.activity.compose.BackHandler
import androidx.annotation.RawRes
import androidx.annotation.StringRes
import androidx.compose.foundation.Image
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
import androidx.compose.foundation.layout.requiredSize
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.text.selection.SelectionContainer
import androidx.compose.material3.Icon
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.draw.rotate
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.res.painterResource
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.text.LinkAnnotation
import androidx.compose.ui.text.SpanStyle
import androidx.compose.ui.text.TextLinkStyles
import androidx.compose.ui.text.buildAnnotatedString
import androidx.compose.ui.text.style.TextDecoration
import androidx.compose.ui.text.withLink
import androidx.compose.ui.unit.dp
import io.github.kukrejakushagra.storrent.BuildConfig
import io.github.kukrejakushagra.storrent.R
import io.github.kukrejakushagra.storrent.ui.common.StorrentIcons
import io.github.kukrejakushagra.storrent.ui.theme.LogoPurple
import io.github.kukrejakushagra.storrent.ui.theme.Radius
import io.github.kukrejakushagra.storrent.ui.theme.Spacing
import io.github.kukrejakushagra.storrent.ui.theme.StorrentTheme
import org.libtorrent4j.LibTorrent

/** The libraries that sTorrent ships, and their licence texts in res/raw. */
internal enum class Licence(val project: String?, @param:StringRes val projectName: Int?, @param:StringRes val licenceName: Int, @param:RawRes val text: Int) {
    Storrent("sTorrent", null, R.string.about_licence_gpl, R.raw.licence_storrent),
    Libtorrent("libtorrent", null, R.string.about_licence_bsd3, R.raw.licence_libtorrent),
    Libtorrent4j("libtorrent4j", null, R.string.about_licence_mit, R.raw.licence_libtorrent4j),
    Boost("Boost", null, R.string.about_licence_bsl, R.raw.licence_boost),
    OpenSsl("OpenSSL", null, R.string.about_licence_apache, R.raw.licence_openssl),
    Geist(null, R.string.about_geist, R.string.about_licence_ofl, R.raw.licence_geist),
}

@Composable
private fun Licence.name(): String = project ?: stringResource(checkNotNull(projectName))

internal data class EngineVersions(val libtorrent: String, val libtorrent4j: String)

/**
 * The versions from the libtorrent4j native library. Null when the library cannot load, for example in
 * unit tests on a computer. Read once: the engine has usually loaded the library already.
 */
internal val engineVersions: EngineVersions? by lazy {
    try {
        EngineVersions(libtorrent = LibTorrent.version(), libtorrent4j = LibTorrent.libtorrent4jVersion())
    } catch (_: LinkageError) {
        null
    } catch (_: RuntimeException) {
        null
    }
}

/** About sTorrent: version, engine, licences of sTorrent, libtorrent, libtorrent4j, Boost, OpenSSL and Geist. */
@Composable
fun AboutScreen(onBack: () -> Unit) {
    var openLicence by rememberSaveable { mutableStateOf<Licence?>(null) }
    val shown = openLicence
    if (shown != null) {
        LicenceTextScreen(shown, onBack = { openLicence = null })
        return
    }

    BackHandler(onBack = onBack)
    val colors = StorrentTheme.colors
    val versions = engineVersions
    ScreenFrame(
        title = stringResource(R.string.about_title),
        onBack = onBack,
        backDescription = stringResource(R.string.settings_back),
    ) {
        Row(
            verticalAlignment = Alignment.CenterVertically,
            horizontalArrangement = Arrangement.spacedBy(14.dp),
            modifier = Modifier.padding(vertical = Spacing.md),
        ) {
            AppMark()
            Column(verticalArrangement = Arrangement.spacedBy(2.dp)) {
                Text(stringResource(R.string.about_name, BuildConfig.VERSION_NAME), style = StorrentTheme.type.title, color = colors.foreground)
                Text(stringResource(R.string.about_summary), style = StorrentTheme.type.small, color = colors.mutedForeground)
            }
        }
        Column(verticalArrangement = Arrangement.spacedBy(Spacing.sm), modifier = Modifier.padding(bottom = Spacing.md)) {
            val engine = if (versions != null) {
                stringResource(R.string.about_engine, versions.libtorrent, versions.libtorrent4j)
            } else {
                stringResource(R.string.about_engine_unknown)
            }
            Text(engine, style = StorrentTheme.type.body, color = colors.foreground)
            Text(stringResource(R.string.about_licence), style = StorrentTheme.type.body, color = colors.foreground)
            val url = stringResource(R.string.about_source_url)
            val sourceLine = stringResource(R.string.about_source, url)
            val linkStart = sourceLine.indexOf(url)
            val source = buildAnnotatedString {
                append(sourceLine.substring(0, linkStart.coerceAtLeast(0)))
                withLink(
                    LinkAnnotation.Url(
                        url,
                        TextLinkStyles(SpanStyle(color = colors.brand, textDecoration = TextDecoration.Underline)),
                    ),
                ) {
                    append(url)
                }
                if (linkStart >= 0) {
                    append(sourceLine.substring(linkStart + url.length))
                }
            }
            Text(source, style = StorrentTheme.type.body, color = colors.foreground)
            Text(stringResource(R.string.about_note), style = StorrentTheme.type.small, color = colors.mutedForeground)
        }
        RowDivider()
        Column(Modifier.padding(top = Spacing.md, bottom = Spacing.xs), verticalArrangement = Arrangement.spacedBy(2.dp)) {
            Text(stringResource(R.string.about_licences), style = StorrentTheme.type.bodyMedium, color = colors.foreground)
            Text(stringResource(R.string.about_licences_hint), style = StorrentTheme.type.small, color = colors.mutedForeground)
        }
        Licence.entries.forEach { licence ->
            LicenceRow(licence, onClick = { openLicence = licence })
        }
        Spacer(Modifier.height(Spacing.lg))
    }
}

@Composable
private fun AppMark() {
    Box(
        Modifier
            .size(48.dp)
            .clip(CircleShape)
            // The icon keeps its own teal in every theme, like the launcher icon.
            .background(LogoPurple),
        contentAlignment = Alignment.Center,
    ) {
        Image(painterResource(R.drawable.ic_launcher_foreground), contentDescription = null, modifier = Modifier.requiredSize(84.dp))
    }
}

@Composable
private fun LicenceRow(licence: Licence, onClick: () -> Unit) {
    val colors = StorrentTheme.colors
    Row(
        Modifier
            .fillMaxWidth()
            .clip(RoundedCornerShape(Radius.row))
            .clickable(role = Role.Button, onClick = onClick)
            .padding(vertical = Spacing.sm),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        Column(Modifier.weight(1f), verticalArrangement = Arrangement.spacedBy(2.dp)) {
            Text(licence.name(), style = StorrentTheme.type.body, color = colors.foreground)
            Text(stringResource(licence.licenceName), style = StorrentTheme.type.small, color = colors.mutedForeground)
        }
        Icon(
            StorrentIcons.ChevronDown,
            contentDescription = null,
            tint = colors.mutedForeground,
            modifier = Modifier
                .size(20.dp)
                .rotate(-90f),
        )
    }
}

/**
 * Joins the lines of each paragraph of a plain-text licence, so the text wraps to the width of a phone.
 * Paragraphs are separated by blank lines, as in every licence file sTorrent ships.
 */
internal fun reflowLicence(text: String): String =
    text.replace("\r\n", "\n")
        .trim()
        .split(Regex("\n(?:[ \t]*\n)+"))
        .joinToString("\n\n") { paragraph -> paragraph.lines().map { it.trim() }.filter { it.isNotEmpty() }.joinToString(" ") }

/** A full licence text in a plain scrolling screen. */
@Composable
private fun LicenceTextScreen(licence: Licence, onBack: () -> Unit) {
    BackHandler(onBack = onBack)
    val context = LocalContext.current
    val text = remember(licence) {
        reflowLicence(context.resources.openRawResource(licence.text).bufferedReader(Charsets.UTF_8).use { it.readText() })
    }
    ScreenFrame(
        title = stringResource(R.string.about_licence_title, licence.name()),
        onBack = onBack,
        backDescription = stringResource(R.string.settings_back),
    ) {
        Text(stringResource(licence.licenceName), style = StorrentTheme.type.small, color = StorrentTheme.colors.mutedForeground)
        SelectionContainer(Modifier.padding(vertical = Spacing.md)) {
            Text(text, style = StorrentTheme.type.small, color = StorrentTheme.colors.foreground)
        }
    }
}
