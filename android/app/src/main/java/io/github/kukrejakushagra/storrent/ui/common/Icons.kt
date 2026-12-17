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
 * Icons shown very small (the filter chips, the speed arrows) use a thicker stroke, so they stay readable.
 */
object StorrentIcons {
    private const val CHIP_STROKE = 2.2f
    private const val SPEED_STROKE = 2.6f

    private fun lineIcon(name: String, vararg paths: String, stroke: Float = 1.5f): ImageVector {
        val builder = ImageVector.Builder(name = name, defaultWidth = 24.dp, defaultHeight = 24.dp, viewportWidth = 24f, viewportHeight = 24f)
        paths.forEach { data ->
            builder.addPath(
                pathData = addPathNodes(data),
                stroke = SolidColor(Color.Black),
                strokeLineWidth = stroke,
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
    val ChevronRight = lineIcon("ChevronRight", "M9 6l6 6-6 6")
    val Minus = lineIcon("Minus", "M6 12h12")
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
    val SelectAll = lineIcon("SelectAll", "M6 3h12a3 3 0 0 1 3 3v12a3 3 0 0 1-3 3H6a3 3 0 0 1-3-3V6a3 3 0 0 1 3-3z", "M8 12l3 3 5-6")

    // The sort menu: one icon per sort field and one per order.
    val Calendar = lineIcon("Calendar", "M5 4h14a2 2 0 0 1 2 2v14a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2V6a2 2 0 0 1 2-2z", "M16 2v4", "M8 2v4", "M3 10h18")
    val TextType = lineIcon("TextType", "M4 7V4h16v3", "M9 20h6", "M12 4v16")
    val Disk = lineIcon(
        "Disk",
        "M22 12H2",
        "M5.45 5.11L2 12v6a2 2 0 0 0 2 2h16a2 2 0 0 0 2-2v-6l-3.45-6.89A2 2 0 0 0 16.76 4H7.24a2 2 0 0 0-1.79 1.11z",
        "M6 16h.01",
        "M10 16h.01",
    )
    val Pie = lineIcon("Pie", "M21.21 15.89A10 10 0 1 1 8 2.83", "M22 12A10 10 0 0 0 12 2v10z")
    val Activity = lineIcon("Activity", "M22 12h-4l-3 9L9 3l-3 9H2")
    val Ratio = lineIcon("Ratio", "M12 4a2 2 0 1 0 0 4a2 2 0 1 0 0-4z", "M5 12h14", "M12 16a2 2 0 1 0 0 4a2 2 0 1 0 0-4z")
    val ArrowDown = lineIcon("ArrowDown", "M12 5v14", "M19 12l-7 7-7-7")
    val ArrowUp = lineIcon("ArrowUp", "M12 19V5", "M5 12l7-7 7 7")
    val DownloadLine = lineIcon("DownloadLine", "M12 4v11", "M7 10l5 5 5-5", "M5 20h14")
    val UploadLine = lineIcon("UploadLine", "M12 20V9", "M7 14l5-5 5 5", "M5 4h14")

    // The tiles of the file list, one per kind of file.
    val FileVideo = lineIcon("FileVideo", "M4 5h10a2 2 0 0 1 2 2v10a2 2 0 0 1-2 2H4a2 2 0 0 1-2-2V7a2 2 0 0 1 2-2z", "M16 10l6-3.5v11L16 14")
    val FileImage = lineIcon(
        "FileImage",
        "M5 3h14a2 2 0 0 1 2 2v14a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2V5a2 2 0 0 1 2-2z",
        "M9 7a2 2 0 1 0 0 4a2 2 0 1 0 0-4z",
        "M21 15l-5-5L5 21",
    )
    val FileAudio = lineIcon("FileAudio", "M9 18V5l12-2v13", "M6 15a3 3 0 1 0 0 6a3 3 0 1 0 0-6z", "M18 13a3 3 0 1 0 0 6a3 3 0 1 0 0-6z")
    val FileDoc = lineIcon("FileDoc", "M14 2H6a2 2 0 0 0-2 2v16a2 2 0 0 0 2 2h12a2 2 0 0 0 2-2V8z", "M14 2v6h6", "M8 13h8", "M8 17h5")
    val FileCode = lineIcon("FileCode", "M16 18l6-6-6-6", "M8 6l-6 6 6 6")
    val FileArchive = lineIcon(
        "FileArchive",
        "M4 3h16a1 1 0 0 1 1 1v3a1 1 0 0 1-1 1H4a1 1 0 0 1-1-1V4a1 1 0 0 1 1-1z",
        "M5 8v11a2 2 0 0 0 2 2h10a2 2 0 0 0 2-2V8",
        "M10 12h4",
    )

    // The filter chips: small icons with a thicker stroke.
    val ChipAll = lineIcon("ChipAll", "M8 6h13", "M8 12h13", "M8 18h13", "M3 6h.01", "M3 12h.01", "M3 18h.01", stroke = CHIP_STROKE)
    val ChipDownloading = lineIcon("ChipDownloading", "M12 4v11", "M7 10l5 5 5-5", "M5 20h14", stroke = CHIP_STROKE)
    val ChipSeeding = lineIcon("ChipSeeding", "M12 20V9", "M7 14l5-5 5 5", "M5 4h14", stroke = CHIP_STROKE)
    val ChipPaused = lineIcon("ChipPaused", "M9 5v14", "M15 5v14", stroke = CHIP_STROKE)
    val ChipErrors = lineIcon("ChipErrors", "M12 3a9 9 0 1 0 0 18a9 9 0 1 0 0-18z", "M12 8v4", "M12 16h.01", stroke = CHIP_STROKE)

    // The direction of a speed, right before the number: down in the brand colour, up in the warning colour.
    val SpeedDown = lineIcon("SpeedDown", "M12 5v14", "M19 12l-7 7-7-7", stroke = SPEED_STROKE)
    val SpeedUp = lineIcon("SpeedUp", "M12 19V5", "M5 12l7-7 7 7", stroke = SPEED_STROKE)
}
