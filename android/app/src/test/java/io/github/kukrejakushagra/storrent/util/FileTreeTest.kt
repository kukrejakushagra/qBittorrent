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

package io.github.kukrejakushagra.storrent.util

import io.github.kukrejakushagra.storrent.engine.FilePriority
import io.github.kukrejakushagra.storrent.engine.FilePriority.First
import io.github.kukrejakushagra.storrent.engine.FilePriority.High
import io.github.kukrejakushagra.storrent.engine.FilePriority.Normal
import io.github.kukrejakushagra.storrent.engine.FilePriority.Skip
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertSame
import org.junit.Assert.assertTrue
import org.junit.Test

class FileTreeTest {
    private val lecture = listOf(
        "Week 02 - Variables/Lecture 02.mp4", // 0
        "README.txt", // 1
        "Week 01 - Welcome/Slides 01.pdf", // 2
        "Week 02 - Variables/Exercises/exercise-1.py", // 3
        "Week 01 - Welcome/Lecture 01.mp4", // 4
        "Syllabus.pdf", // 5
        "week 03/Loops.mp4", // 6
    )

    @Test
    fun foldersFirstThenFilesEachByName() {
        val tree = FileTree.build(lecture)
        assertTrue(tree.hasFolders)
        assertEquals(listOf("Week 01 - Welcome", "Week 02 - Variables", "week 03"), tree.root.folders.map { it.name })
        assertEquals(listOf(1, 5), tree.root.files)
        val week2 = tree.root.folders[1]
        assertEquals("Week 02 - Variables", week2.path)
        assertEquals(listOf("Exercises"), week2.folders.map { it.name })
        assertEquals("Week 02 - Variables/Exercises", week2.folders[0].path)
        assertEquals(listOf(0), week2.files)
        assertEquals(listOf(0, 3), week2.allFiles)
        assertEquals(listOf(4, 2), tree.root.folders[0].files)
        assertEquals(4, tree.root.folderCount)
        assertEquals("exercise-1.py", tree.name(3))
    }

    @Test
    fun findFollowsThePath() {
        val tree = FileTree.build(lecture)
        assertSame(tree.root, tree.root.find(""))
        assertEquals("Exercises", tree.root.find("Week 02 - Variables/Exercises")?.name)
        assertNull(tree.root.find("Week 02 - Variables/Nothing"))
        assertNull(tree.root.find("Nothing"))
    }

    @Test
    fun theTorrentsOwnTopFolderIsTheRoot() {
        val tree = FileTree.build(listOf("Course/a.txt", "Course/Week 1/b.txt"), rootName = "Course")
        assertEquals(listOf("Week 1"), tree.root.folders.map { it.name })
        assertEquals("Week 1/b.txt", tree.paths[1])
        // Only when every file is in it.
        val mixed = FileTree.build(listOf("Course/a.txt", "other.txt"), rootName = "Course")
        assertEquals(listOf("Course"), mixed.root.folders.map { it.name })
        // A single file with the name of the torrent stays a file.
        assertFalse(FileTree.build(listOf("Course"), rootName = "Course").hasFolders)
    }

    @Test
    fun withoutFoldersItIsAPlainList() {
        val tree = FileTree.build(listOf("b.iso", "a.iso", "B.txt"))
        assertFalse(tree.hasFolders)
        assertEquals(listOf(1, 0, 2), tree.root.files)
        assertEquals(0, tree.root.folderCount)
    }

    @Test
    fun theTreeShowsOpenFoldersOnly() {
        val tree = FileTree.build(lecture)
        val rows = tree.visibleRows { node, depth -> FileTree.startsOpen(depth) }
        val shown = rows.map {
            when (it) {
                is TreeRow.Folder -> "${"  ".repeat(it.depth)}[${it.node.name}${if (it.isOpen) " open" else ""}]"
                is TreeRow.File -> "${"  ".repeat(it.depth)}${tree.name(it.position)}"
            }
        }
        assertEquals(
            listOf(
                "[Week 01 - Welcome open]",
                "  Lecture 01.mp4",
                "  Slides 01.pdf",
                "[Week 02 - Variables open]",
                "  [Exercises]",
                "  Lecture 02.mp4",
                "[week 03 open]",
                "  Loops.mp4",
                "README.txt",
                "Syllabus.pdf",
            ),
            shown,
        )
        val closed = tree.visibleRows { node, _ -> node.path != "Week 01 - Welcome" }
        assertEquals(9, closed.size) // two files hidden, the exercise shown
        assertTrue(closed.any { it is TreeRow.File && it.position == 3 && it.depth == 2 })
    }

    @Test
    fun ticksOfAFolder() {
        assertEquals(Tick.On, FileSelection.tick(listOf(Normal, High, Skip), listOf(0, 1)))
        assertEquals(Tick.Some, FileSelection.tick(listOf(Normal, High, Skip), listOf(0, 2)))
        assertEquals(Tick.Off, FileSelection.tick(listOf(Normal, High, Skip), listOf(2)))
        assertEquals(Tick.Off, FileSelection.tick(listOf(Normal), emptyList()))
    }

    @Test
    fun aFolderBoxTicksAllUnlessAllAreTicked() {
        val remembered = { position: Int -> if (position == 1) First else Normal }
        // mixed -> all on, and an unticked file gets its priority from before back
        assertEquals(listOf(High, First, Normal), FileSelection.toggleFolder(listOf(High, Skip, Normal), listOf(0, 1), remembered))
        // all on -> all off
        assertEquals(listOf(Skip, Skip, Normal), FileSelection.toggleFolder(listOf(High, First, Normal), listOf(0, 1), remembered))
        // off -> on
        assertEquals(listOf(Normal, First, Skip), FileSelection.toggleFolder(listOf(Skip, Skip, Skip), listOf(0, 1), remembered))
    }

    @Test
    fun folderStatus() {
        val files = listOf(
            FileFacts(size = 300, progress = 1f, priority = Normal),
            FileFacts(size = 100, progress = 0f, priority = Normal),
            FileFacts(size = 600, progress = 0.5f, priority = Skip),
        )
        val mixed = FileSelection.summary(files, listOf(0, 1, 2))
        assertEquals(3, mixed.fileCount)
        assertEquals(1000, mixed.size)
        assertEquals(Tick.Some, mixed.tick)
        assertEquals(0.75f, mixed.progress, 0.0001f)
        assertEquals("75%", mixed.status) // of the wanted files only
        assertEquals("Done", FileSelection.summary(files, listOf(0, 2)).status)
        assertEquals("Skipped", FileSelection.summary(files, listOf(2)).status)
        assertEquals(Tick.Off, FileSelection.summary(files, listOf(2)).tick)
        // Wanted files of zero bytes are done.
        assertEquals("Done", FileSelection.summary(listOf(FileFacts(0, 0f, Normal)), listOf(0)).status)
    }

    @Test
    fun commonPriorityOfTheTickedFiles() {
        assertEquals(Normal, FileSelection.commonPriority(listOf(Skip, Skip), listOf(0, 1)))
        assertEquals(High, FileSelection.commonPriority(listOf(High, Skip, High), listOf(0, 1, 2)))
        assertNull(FileSelection.commonPriority(listOf(High, First, Normal), listOf(0, 1)))
        assertEquals(Normal, FileSelection.commonPriority(listOf(High, First, Normal), listOf(2)))
    }

    @Test
    fun folderPriorityOnlyForTheTickedFilesAndFilePriorityTicks() {
        assertEquals(listOf(First, Skip, Normal), FileSelection.setFolderPriority(listOf(Normal, Skip, Normal), listOf(0, 1), First))
        assertEquals(listOf(Skip, High), FileSelection.setFilePriority(listOf(Skip, Skip), 1, High))
    }

    @Test
    fun selectNoneThenRestoreAndUndo() {
        val picked = listOf(Normal, Skip, High, Skip)
        // Some ticked: "Select all" saves them.
        val all = FileSelection.selectAllOrNone(picked) { Normal }
        assertEquals(listOf(Normal, Normal, High, Normal), all.priorities)
        assertEquals(picked, all.saved)
        assertEquals("All 4 files selected.", all.toast)
        assertEquals(2, FileSelection.restoreCount(all.saved, all.priorities))

        // All ticked: "Select none" keeps the saved selection as it was.
        val none = FileSelection.selectAllOrNone(all.priorities) { Normal }
        assertEquals(List(4) { Skip }, none.priorities)
        assertNull(none.saved)
        assertEquals("No files selected. Nothing downloads now.", none.toast)
        assertEquals(2, FileSelection.restoreCount(picked, none.priorities))

        // None ticked: "Select all" without a toast; the remembered priorities come back.
        val back = FileSelection.selectAllOrNone(none.priorities) { if (it == 2) High else Normal }
        assertEquals(listOf(Normal, Normal, High, Normal), back.priorities)
        assertNull(back.toast)
        assertNull(back.saved)

        // Restore brings back the ticks; ticked files keep the priority they have now.
        val restored = FileSelection.restore(listOf(First, Normal, Skip, Normal), picked)
        assertEquals(listOf(First, Skip, High, Skip), restored)
        assertNull(FileSelection.restoreCount(picked, restored))
        assertNull(FileSelection.restoreCount(null, restored))
        assertNull(FileSelection.restoreCount(picked, listOf(Normal)))

        // Undo is the list from before: the changes to send are only the files that differ.
        assertEquals(mapOf(0 to Normal, 2 to Skip), FileSelection.changes(restored, listOf(Normal, Skip, Skip, Skip)))
    }

    @Test
    fun untickAndTickAgainKeepsThePriority() {
        val off = FileSelection.setTicks(listOf(High, Normal), listOf(0), ticked = false) { Normal }
        assertEquals(listOf<FilePriority>(Skip, Normal), off)
        assertEquals(listOf(High, Normal), FileSelection.setTicks(off, listOf(0), ticked = true) { High })
        // A remembered Skip is not a priority to give back.
        assertEquals(listOf(Normal, Normal), FileSelection.setTicks(off, listOf(0), ticked = true) { Skip })
    }
}
