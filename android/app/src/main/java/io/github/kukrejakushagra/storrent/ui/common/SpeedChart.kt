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

import androidx.compose.foundation.Canvas
import androidx.compose.foundation.gestures.awaitEachGesture
import androidx.compose.foundation.gestures.awaitFirstDown
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Rect
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.ColorFilter
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.graphics.StrokeCap
import androidx.compose.ui.graphics.StrokeJoin
import androidx.compose.ui.graphics.drawscope.DrawScope
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.graphics.drawscope.clipRect
import androidx.compose.ui.graphics.drawscope.translate
import androidx.compose.ui.graphics.painter.Painter
import androidx.compose.ui.graphics.vector.rememberVectorPainter
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.semantics.contentDescription
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.text.TextMeasurer
import androidx.compose.ui.text.TextStyle
import androidx.compose.ui.text.drawText
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.rememberTextMeasurer
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.dp
import io.github.kukrejakushagra.storrent.engine.SpeedSample
import io.github.kukrejakushagra.storrent.ui.theme.StorrentTheme
import io.github.kukrejakushagra.storrent.util.Format
import kotlin.math.abs
import kotlin.math.floor
import kotlin.math.roundToInt

// The speed graph of the details, drawn like src/gui/minimal/speedchart.cpp: a legend with an arrow icon and the
// value of each line (" avg" after it for the longer ranges), a scale with three grid lines, the start and "now" under it,
// the download line in the brand colour with a soft fill and the upload line in the warning colour.
// Touching the graph shows the values of that point.

/** The top of the scale: the smallest round speed that is not below the fastest sample. */
fun niceMaximum(value: Long): Long {
    val floorValue = 10L * 1024 // an idle torrent still gets a scale
    if (value <= floorValue) {
        return floorValue
    }
    var unit = 1024L
    while ((value / unit) >= 1000) {
        unit *= 1024
    }
    val amount = value.toDouble() / unit
    for (step in listOf(1, 2, 4, 5, 10, 20, 40, 50, 100, 200, 400, 500, 1000)) {
        if (amount <= step) {
            return step * unit
        }
    }
    return 1024 * unit
}

/** The time spans of the speed graph. */
enum class SpeedRange(val label: String) {
    LastMinute("Last minute"),
    LastHour("Last hour"),
    SinceAdded("Since added"),
}

/**
 * The speed graph. `samples` are oldest first. `average` true: the legend shows the average of all points with
 * " avg" after it (Last hour, Since added); false: the newest point. `startLabel` is under the left end, for example
 * "1 min ago", and `pointAgo` names a touched point by how many points it is before the newest.
 */
@Composable
fun SpeedChart(
    samples: List<SpeedSample>,
    modifier: Modifier = Modifier,
    height: Dp = 140.dp,
    average: Boolean = false,
    startLabel: String = "1 min ago",
    pointAgo: (Int) -> String = { if (it == 0) "now" else "$it s ago" },
) {
    val colors = StorrentTheme.colors
    val small = StorrentTheme.type.small
    val measurer = rememberTextMeasurer()
    var touched by remember { mutableIntStateOf(-1) }
    val shown = legendValues(samples, average)
    val what = if (average) "Average download and upload speed" else "Download and upload speed"
    val description = "$what from $startLabel to now: ${DOWNLOAD_SPEED.lowercase()} ${Format.speed(shown.downloadSpeed)}, " +
        "${UPLOAD_SPEED.lowercase()} ${Format.speed(shown.uploadSpeed)}"
    val downIcon = rememberVectorPainter(StorrentIcons.SpeedDown)
    val upIcon = rememberVectorPainter(StorrentIcons.SpeedUp)

    Canvas(
        modifier
            .fillMaxWidth()
            .height(height)
            .semantics { contentDescription = description }
            .pointerInput(samples.size) {
                val left = scaleWidth(measurer, small) + SCALE_GAP.dp.toPx()
                awaitEachGesture {
                    val down = awaitFirstDown()
                    touched = sampleAt(down.position.x, size.width.toFloat(), samples.size, left)
                    while (true) {
                        val event = awaitPointerEvent()
                        val change = event.changes.firstOrNull() ?: break
                        if (!change.pressed) {
                            break
                        }
                        // A sideways drag reads the graph, so it must not also swipe to the next tab.
                        // An up or down drag is left to the list around the graph.
                        val move = change.position - change.previousPosition
                        if (abs(move.x) > abs(move.y)) {
                            change.consume()
                        }
                        touched = sampleAt(change.position.x, size.width.toFloat(), samples.size, left)
                    }
                    touched = -1
                }
            },
    ) {
        val palette = ChartPalette(
            download = colors.brand,
            upload = colors.warning,
            muted = colors.mutedForeground,
            text = colors.foreground,
            grid = colors.border,
            background = colors.background,
        )
        val labels = ChartLabels(startLabel, average, pointAgo)
        drawChart(samples, touched, measurer, small, palette, LegendIcons(downIcon, upIcon), labels)
    }
}

/** The newest point, or the average of all points. */
private fun legendValues(samples: List<SpeedSample>, average: Boolean): SpeedSample = when {
    samples.isEmpty() -> SpeedSample(0, 0)
    average -> SpeedSample(samples.sumOf { it.downloadSpeed } / samples.size, samples.sumOf { it.uploadSpeed } / samples.size)
    else -> samples.last()
}

private class ChartLabels(val start: String, val average: Boolean, val pointAgo: (Int) -> String)

private class LegendIcons(val download: Painter, val upload: Painter)

private data class ChartPalette(
    val download: Color,
    val upload: Color,
    val muted: Color,
    val text: Color,
    val grid: Color,
    val background: Color,
)

private const val LEGEND_HEIGHT = 16f
private const val LEGEND_GAP = 10f
private const val AXIS_HEIGHT = 16f
private const val AXIS_GAP = 4f
private const val SCALE_GAP = 8f

private fun scaleWidth(measurer: TextMeasurer, style: TextStyle): Float =
    measurer.measure(Format.speed(888 * 1024), style).size.width.toFloat()

private fun DrawScope.plotRect(scaleWidth: Float): Rect {
    val left = scaleWidth + SCALE_GAP.dp.toPx()
    val top = (LEGEND_HEIGHT + LEGEND_GAP).dp.toPx()
    val bottom = size.height - (AXIS_HEIGHT + AXIS_GAP).dp.toPx()
    return Rect(left, top, size.width - 1f, maxOf(bottom, top + 10f))
}

private fun sampleAt(x: Float, width: Float, count: Int, left: Float): Int {
    if (count < 2) {
        return -1
    }
    val step = (width - left) / (count - 1)
    if (step <= 0f) {
        return -1
    }
    return ((x - left) / step).roundToInt().coerceIn(0, count - 1)
}

private fun DrawScope.drawChart(
    samples: List<SpeedSample>,
    touched: Int,
    measurer: TextMeasurer,
    small: TextStyle,
    palette: ChartPalette,
    icons: LegendIcons,
    labels: ChartLabels,
) {
    val hasTouch = touched in samples.indices
    val shownSample = if (hasTouch) samples[touched] else legendValues(samples, labels.average)
    val downloadValue = shownSample.downloadSpeed
    val uploadValue = shownSample.uploadSpeed
    val showAverage = labels.average && !hasTouch
    val legendHeight = LEGEND_HEIGHT.dp.toPx()
    val valueStyle = small.copy(fontWeight = FontWeight.SemiBold)

    // legend: an arrow in the colour of the line, then its value in bold
    var x = 0f
    fun legendItem(icon: Painter, color: Color, value: Long) {
        val iconSize = 14.dp.toPx()
        translate(left = x, top = (legendHeight - iconSize) / 2) {
            with(icon) { draw(Size(iconSize, iconSize), colorFilter = ColorFilter.tint(color)) }
        }
        x += iconSize + 4.dp.toPx()
        val valueLayout = measurer.measure(Format.speed(value), valueStyle.copy(color = palette.text))
        drawText(valueLayout, topLeft = Offset(x, (legendHeight - valueLayout.size.height) / 2))
        x += valueLayout.size.width
        if (showAverage) {
            val avgLayout = measurer.measure(" avg", small.copy(color = palette.muted))
            drawText(avgLayout, topLeft = Offset(x, (legendHeight - avgLayout.size.height) / 2))
            x += avgLayout.size.width
        }
        x += 16.dp.toPx()
    }
    legendItem(icons.download, palette.download, downloadValue)
    legendItem(icons.upload, palette.upload, uploadValue)
    if (hasTouch) {
        val whenText = labels.pointAgo(samples.lastIndex - touched)
        val layout = measurer.measure(whenText, small.copy(color = palette.muted))
        if (x + layout.size.width <= size.width) {
            drawText(layout, topLeft = Offset(size.width - layout.size.width, (legendHeight - layout.size.height) / 2))
        }
    }

    // scale and grid
    val plot = plotRect(scaleWidth(measurer, small))
    val fastest = maxOf(samples.maxOfOrNull { it.downloadSpeed } ?: 0, samples.maxOfOrNull { it.uploadSpeed } ?: 0)
    val maximum = niceMaximum(fastest)
    for (i in 0..2) {
        val y = floor(plot.top + (plot.height * i / 2)) + 0.5f
        drawLine(palette.grid, Offset(plot.left, y), Offset(plot.right, y), strokeWidth = 1.dp.toPx())
        val label = if (i == 2) "0" else Format.speed(maximum / (i + 1))
        val layout = measurer.measure(label, small.copy(color = palette.muted))
        drawText(layout, topLeft = Offset(plot.left - SCALE_GAP.dp.toPx() - layout.size.width, y - layout.size.height / 2))
    }

    // time axis
    val axisTop = plot.bottom + AXIS_GAP.dp.toPx()
    val start = measurer.measure(labels.start, small.copy(color = palette.muted))
    drawText(start, topLeft = Offset(plot.left, axisTop))
    val end = measurer.measure("now", small.copy(color = palette.muted))
    drawText(end, topLeft = Offset(plot.right - end.size.width, axisTop))

    // lines
    val downloadPoints = linePoints(samples.map { it.downloadSpeed }, plot, maximum)
    val uploadPoints = linePoints(samples.map { it.uploadSpeed }, plot, maximum)
    val stroke = Stroke(width = 1.5.dp.toPx(), cap = StrokeCap.Round, join = StrokeJoin.Round)
    if (downloadPoints.isNotEmpty()) {
        val fill = Path().apply {
            moveTo(plot.left, plot.bottom)
            downloadPoints.forEach { lineTo(it.x, it.y) }
            lineTo(plot.right, plot.bottom)
            close()
        }
        drawPath(fill, palette.download.copy(alpha = 0.14f))
    }
    clipRect(plot.left - 1f, plot.top - 2f, plot.right + 1f, plot.bottom + 2f) {
        if (uploadPoints.isNotEmpty()) {
            drawPath(polyline(uploadPoints), palette.upload, style = stroke)
        }
        if (downloadPoints.isNotEmpty()) {
            drawPath(polyline(downloadPoints), palette.download, style = stroke)
        }
    }

    // the touched sample
    if (hasTouch && touched < downloadPoints.size) {
        val point = downloadPoints[touched]
        drawLine(palette.muted, Offset(point.x, plot.top), Offset(point.x, plot.bottom), strokeWidth = 1.dp.toPx())
        val radius = 3.5.dp.toPx()
        uploadPoints.getOrNull(touched)?.let {
            drawCircle(palette.upload, radius, it)
            drawCircle(palette.background, radius, it, style = Stroke(1.5.dp.toPx()))
        }
        drawCircle(palette.download, radius, point)
        drawCircle(palette.background, radius, point, style = Stroke(1.5.dp.toPx()))
    }
}

private fun linePoints(values: List<Long>, plot: Rect, maximum: Long): List<Offset> {
    if (values.size < 2) {
        return emptyList()
    }
    val step = plot.width / (values.size - 1)
    return values.mapIndexed { index, value ->
        val share = (value.toFloat() / maximum).coerceIn(0f, 1f)
        Offset(plot.left + index * step, plot.bottom - share * plot.height)
    }
}

private fun polyline(points: List<Offset>): Path = Path().apply {
    moveTo(points.first().x, points.first().y)
    points.drop(1).forEach { lineTo(it.x, it.y) }
}
