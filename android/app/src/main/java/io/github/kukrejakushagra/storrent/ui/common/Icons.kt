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

package io.github.kukrejakushagra.storrent.ui.common

import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.SolidColor
import androidx.compose.ui.graphics.StrokeCap
import androidx.compose.ui.graphics.StrokeJoin
import androidx.compose.ui.graphics.vector.ImageVector
import androidx.compose.ui.graphics.vector.addPathNodes
import androidx.compose.ui.unit.dp

/**
 * Simple line icons on a 24 unit grid with a 1.5 unit stroke, like the desktop icons in MinimalTheme.
 * They are drawn in the current content colour (Icon tints them). Add new icons here with the same style.
 */
object StorrentIcons {
    private fun lineIcon(name: String, vararg paths: String): ImageVector {
        val builder = ImageVector.Builder(name = name, defaultWidth = 24.dp, defaultHeight = 24.dp, viewportWidth = 24f, viewportHeight = 24f)
        paths.forEach { data ->
            builder.addPath(
                pathData = addPathNodes(data),
                stroke = SolidColor(Color.Black),
                strokeLineWidth = 1.5f,
                strokeLineCap = StrokeCap.Round,
                strokeLineJoin = StrokeJoin.Round,
            )
        }
        return builder.build()
    }

    /** An icon of filled shapes, for marks that must stay solid at small sizes (the three dots of "More"). */
    private fun solidIcon(name: String, vararg paths: String): ImageVector {
        val builder = ImageVector.Builder(name = name, defaultWidth = 24.dp, defaultHeight = 24.dp, viewportWidth = 24f, viewportHeight = 24f)
        paths.forEach { data -> builder.addPath(pathData = addPathNodes(data), fill = SolidColor(Color.Black)) }
        return builder.build()
    }

    val Add = lineIcon("Add", "M12 5v14", "M5 12h14")
    val Close = lineIcon("Close", "M6 6l12 12", "M18 6L6 18")
    val Back = lineIcon("Back", "M15 5l-7 7 7 7")
    val Check = lineIcon("Check", "M5 12.5l4.5 4.5L19 7.5")
    val ChevronDown = lineIcon("ChevronDown", "M6 9l6 6 6-6")
    val More = solidIcon(
        "More",
        "M12 3.8a1.9 1.9 0 1 0 0 3.8a1.9 1.9 0 1 0 0-3.8z",
        "M12 10.1a1.9 1.9 0 1 0 0 3.8a1.9 1.9 0 1 0 0-3.8z",
        "M12 16.4a1.9 1.9 0 1 0 0 3.8a1.9 1.9 0 1 0 0-3.8z",
    )
    val Search = lineIcon("Search", "M10.5 4a6.5 6.5 0 1 0 0 13a6.5 6.5 0 1 0 0-13z", "M15.5 15.5L20 20")
    val Pause = lineIcon("Pause", "M9 6v12", "M15 6v12")
    val Play = lineIcon("Play", "M8 5.5v13l10.5-6.5z")
    val Folder = lineIcon("Folder", "M3.5 7.5a2 2 0 0 1 2-2h4l2 2.5h7a2 2 0 0 1 2 2v7.5a2 2 0 0 1-2 2h-13a2 2 0 0 1-2-2z")
    val File = lineIcon("File", "M7 3.5h7l4.5 4.5v12.5h-11.5z", "M14 3.5V8h4.5")
    val Upload = lineIcon("Upload", "M12 15V4.5", "M7.5 9L12 4.5 16.5 9", "M5 15v3.5a1.5 1.5 0 0 0 1.5 1.5h11a1.5 1.5 0 0 0 1.5-1.5V15")
    val Download = lineIcon("Download", "M12 4.5V15", "M7.5 10.5L12 15l4.5-4.5", "M5 15v3.5a1.5 1.5 0 0 0 1.5 1.5h11a1.5 1.5 0 0 0 1.5-1.5V15")
    val Link = lineIcon(
        "Link",
        "M10 14a4 4 0 0 0 5.66 0l3-3a4 4 0 0 0-5.66-5.66l-1 1",
        "M14 10a4 4 0 0 0-5.66 0l-3 3a4 4 0 0 0 5.66 5.66l1-1",
    )
    val Copy = lineIcon("Copy", "M9 9h10.5v10.5H9z", "M15 9V4.5H4.5V15H9")
    val Trash = lineIcon("Trash", "M4.5 7h15", "M9.5 7V4.5h5V7", "M6.5 7l1 12.5h9l1-12.5")
    val Refresh = lineIcon("Refresh", "M19.5 12a7.5 7.5 0 1 1-2.2-5.3", "M19.5 4.5v4.5H15")
    val Settings = lineIcon(
        "Settings",
        "M12 9a3 3 0 1 0 0 6a3 3 0 1 0 0-6z",
        "M12 3v2.5", "M12 18.5V21", "M3 12h2.5", "M18.5 12H21",
        "M5.6 5.6l1.8 1.8", "M16.6 16.6l1.8 1.8", "M5.6 18.4l1.8-1.8", "M16.6 7.4l1.8-1.8",
    )
    val Sort = lineIcon("Sort", "M7 5v14", "M4 16l3 3 3-3", "M17 19V5", "M14 8l3-3 3 3")
    val Wifi = lineIcon("Wifi", "M3.5 9a12 12 0 0 1 17 0", "M6.5 12.5a7.5 7.5 0 0 1 11 0", "M9.5 16a3 3 0 0 1 5 0", "M12 19.5h.01")
    val Send = lineIcon("Send", "M20.5 3.5L10 14", "M20.5 3.5l-6.5 17-4-6.5-6.5-4z")
    val Exit = lineIcon("Exit", "M12 3.5V11", "M7 6.2a7.5 7.5 0 1 0 10 0")
    val Info = lineIcon("Info", "M12 3.5a8.5 8.5 0 1 0 0 17a8.5 8.5 0 1 0 0-17z", "M12 11v5", "M12 8h.01")
}
