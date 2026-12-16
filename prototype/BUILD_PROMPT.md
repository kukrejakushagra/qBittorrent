# Build prompt: sTorrent, a minimal interface for qBittorrent

This file is one complete prompt. Give all of it to a coding agent that has this repository checked out.
The agent should be able to finish the work without asking questions.

Everything from section 1 to the end of this file is the prompt.

## 1. Your task

Build **sTorrent**: a small, calm desktop interface on top of the qBittorrent engine in this repository.
The owner of this fork wants to use it every day on a Windows PC.

You must deliver:

1. A working Qt Widgets application named sTorrent, built from this repository.
1. A Windows x64 setup EXE and a portable ZIP, built by GitHub Actions on this fork. This is the most important deliverable.
1. A Linux x86_64 AppImage, built by GitHub Actions on this fork. This is second priority.

Not in scope: Android, macOS, the Web UI, RSS, the search engine plugins, and any new protocol feature.
qBittorrent has no Android port. Do not start one.

Work on the branch you were given. Commit in small steps. Do not open a pull request unless the owner asks.

## 2. Read these files first

Read them in this order before you write code.

1. `AGENTS.md`, `CONTRIBUTING.md` and `CODING_GUIDELINES.md` in the repository root. They are rules, not suggestions.
1. `prototype/README.md`. It explains the design prototype.
1. `prototype/minimal-ui/canvas/Main.dc.html`. This is the main window. The markup at the top is the layout. The script at the bottom is the behaviour. Read both fully.
1. `prototype/minimal-ui/canvas/Mini.dc.html`, `Menus.dc.html` and `States.dc.html`. They show the mini view, the right-click menus, and every empty and error state.
1. `prototype/minimal-ui/canvas/kds-tokens.css`. These are the colours, spacing and radius values.
1. `src/app/application.cpp`, `src/gui/mainwindow.cpp`, `src/gui/interfaces/iguiapplication.h`, `src/base/bittorrent/session.h`, `src/base/bittorrent/torrent.h` and `src/base/bittorrent/torrentcontenthandler.h`.
1. `dist/windows/qbittorrent.nsi`, `dist/windows/config.nsh`, `.github/workflows/ci_windows.yaml` and `.github/workflows/ci_ubuntu.yaml`.

The `.dc.html` files only run inside the Claude design canvas. Do not try to run them. Read them as a specification.
When this prompt and the prototype disagree, this prompt wins. When this prompt is silent, the prototype wins.

## 3. Decisions that are already made

Do not ask about these again.

| Topic | Decision |
| --- | --- |
| Name | sTorrent. Lower-case s, upper-case T. |
| Toolkit | Qt Widgets, C++, the same stack as qBittorrent. No QML, no web view, no Electron. |
| Engine | Reuse `BitTorrent::Session` and the rest of `src/base` unchanged where possible. |
| Look | Kushagra Design System 2: zinc neutral surfaces ("Graphite"), a blue accent, pill-shaped controls, Geist font. Solid surfaces only. Qt cannot draw the glass effect, so do not imitate it. |
| Theme | System (follows the Windows light or dark setting), Light, Dark or Sepia. Chosen in Settings; System is the default. |
| Features kept | Add, pause, resume, remove, choose files, search, filter, sort, details, trackers, a mini view, a few settings. |
| Features removed from view | RSS, search plugins, categories, tags, speed limits, scheduler, Web UI settings, the log view, the statistics dialog, the advanced options. |
| Classic interface | Keep it in the code and reachable with a command-line flag (section 5.2). Do not delete it. |
| Android | Skipped. |
| Coexistence | sTorrent must install and run next to an official qBittorrent without sharing settings, torrents, or registry keys. |

## 4. Platforms and deliverables

| Platform | Deliverable | Required |
| --- | --- | --- |
| Windows 10 and 11, x64 | `sTorrent-<version>-x64-setup.exe` (NSIS) | Yes |
| Windows 10 and 11, x64 | `sTorrent-<version>-x64-portable.zip` | Yes |
| Linux x86_64 | `sTorrent-<version>-x86_64.AppImage` | Yes, after Windows works |
| Android | None. qBittorrent has no Android port. | No |
| macOS | None. | No |

The EXE is not code signed. Windows SmartScreen will warn on first run. Say this in the release notes. Do not try to hide it.

## 5. Architecture

### 5.1 Where the code goes

- Put all new interface code in `src/gui/minimal/`. Add the files to `src/gui/CMakeLists.txt` (the `qbt_gui` static library).
- Keep changes to existing files small. This fork will be rebased on upstream qBittorrent later, and small changes make that easy.
- Do not copy engine code. Call it.
- Every user-visible string goes through `tr()`. Do not edit any `.ts` translation file.

Suggested classes. You may rename them, but keep one job per class.

| Class | Job |
| --- | --- |
| `MinimalWindow` | The main window: header, filter row, selection bar, list or table, details pane, toast. |
| `TorrentCardDelegate` | Paints one row of the list view. |
| `MinimalFilterModel` | A proxy model over `TransferListModel` for search, status filter and sort. |
| `DetailsPane` | The right pane with the Overview, Files, Peers and Trackers tabs. |
| `SpeedHistory` | Keeps the last 60 seconds of speed per torrent and per file. |
| `SpeedChart`, `Sparkline` | Small painted widgets for the graphs. |
| `MiniWindow` | The mini view. |
| `AddTorrentDialog`, `RemoveDialog`, `AddTrackersDialog`, `SettingsDialog` | The four dialogs. Do not reuse the classic dialogs with the same purpose. They show far more than this design allows. |
| `MinimalTheme` | Builds the palette and the style sheet from the tokens in section 6. |
| `Toast` | The short message at the bottom of the window. |

### 5.2 Starting the right window

- `src/app/application.cpp` creates the classic window with `m_window = new MainWindow(this, windowState, instanceName())`.
- Make the minimal window the default. Create the classic `MainWindow` only when the app starts with a new `--classic-ui` flag. Add the flag next to the existing command-line options.
- Never show both windows in one process.
- `IGUIApplication::mainWindow()` is used outside `application.*` in about 12 places (`guiaddtorrentmanager.cpp`, `advancedsettings.cpp`, `transferlistwidget.cpp` and others). Read every call site. Most of them only need a parent widget for a dialog. Choose the smallest change that keeps both windows working, for example a second accessor that returns a `QWidget *` parent. Code that needs real `MainWindow` methods must check for null in minimal mode.
- `Application::allTorrentsFinished()` passes `m_window` to `ShutdownConfirmDialog`. It must work with the minimal window too.

### 5.3 Engine calls to use

These names were checked in this repository. Check the signatures again before you use them.

| Need | Use |
| --- | --- |
| List of torrents and live updates | `BitTorrent::Session::instance()`, `torrents()`, signals such as `torrentAdded`, `torrentsUpdated`, `torrentFinished`; or the existing `TransferListModel` |
| Add a magnet or file | `GUIAddTorrentManager::addTorrent(source, params, option)` or `Session::addTorrent()`. Use the option that skips the classic add dialog. |
| File list of a magnet before adding | `Session::downloadMetadata()` and `cancelDownloadMetadata()` |
| Pause and resume | `Torrent::stop()` and `Torrent::start()` |
| Remove | `Session::removeTorrent(id, TorrentRemoveOption::KeepContent)` or `RemoveContent` |
| Check files again | `Torrent::forceRecheck()` |
| Progress, size, speed, time left, ratio, seeds, peers | `Torrent::progress()`, `wantedSize()`, `totalSize()`, `eta()`, `realRatio()`, `seedsCount()`, the speed getters, `state()` |
| Files | `filePaths()`, `filePath(index)`, `filesProgress()`, `filePriorities()`, `prioritizeFiles()` from `TorrentContentHandler` |
| File priority values | `BitTorrent::DownloadPriority`: `Ignored`, `Normal`, `High`, `Maximum` |
| Peers | `Torrent::fetchPeerInfo()`. It returns a `QFuture`. Do not block the interface thread. |
| Trackers of one torrent | `Torrent::trackers()` and `Torrent::addTrackers()` |
| Trackers for every new torrent | `Session::setAddTrackersEnabled()` and `Session::setAdditionalTrackers()` |
| Magnet link text | `Torrent::createMagnetURI()` |
| Open a folder, or a folder with one file selected | `Utils::Gui::openPath()` and `Utils::Gui::openFolderSelect()` in `src/gui/utils.h` |
| Connection limits | `Session::setMaxConnections()` and `Session::setMaxConnectionsPerTorrent()` |
| Start with Windows | `Preferences::setWinStartup()` |
| Keep the PC awake | `Preferences::setPreventFromSuspendWhenDownloading()` and the code in `src/gui/powermanagement/` |
| Action when downloads finish | `Preferences::setShutdownWhenDownloadsComplete()`, `setSuspendWhenDownloadsComplete()`, `setShutdownqBTWhenDownloadsComplete()`; handled in `Application::allTorrentsFinished()` |

Per-file speed does not exist in libtorrent. Compute it in `SpeedHistory`: on each update, take the change in `filesProgress()[i]` times the file size, divided by the time since the last sample. Smooth it over three samples. Show zero for files that are done or skipped.

## 6. Visual design

Build one palette and one style sheet in `MinimalTheme`. Use these values. The theme is "Graphite + blue": zinc neutrals with black or white primary buttons, and one blue for downloads and selection. Sepia keeps its warm paper neutrals. Every text pair has a contrast of 5 to 1 or better.

| Token | Light | Dark | Sepia | Used for |
| --- | --- | --- | --- | --- |
| `background` | `#ffffff` | `#09090b` | `#f5ecd9` | Window and pane background |
| `foreground` | `#09090b` | `#fafafa` | `#33261a` | Main text, icon-only buttons, menu icons |
| `primary` | `#18181b` | `#fafafa` | `#33261a` | Primary button fill, ticked checkbox |
| `primary-foreground` | `#fafafa` | `#18181b` | `#fbf4e4` | Text on a primary button |
| `secondary` | `#f4f4f5` | `#222226` | `#ebdfc6` | Selection bar, unselected tab strip, progress track |
| `muted-foreground` | `#63636b` | `#a1a1aa` | `#6b5840` | Status lines, labels, hints |
| `accent` | `#f4f4f5` | `#222226` | `#ebdfc6` | Hover, and the selected row |
| `border` | `#e4e4e7` | `#2a2a2e` | `#dccdb0` | Lines and outlines |
| `ring` | `#0369a1` | `#38bdf8` | `#1d6688` | Keyboard focus ring, 2 px, 2 px offset |
| `brand` | `#0369a1` | `#38bdf8` | `#1d6688` | The blue: download progress (a light-to-deep gradient, flat in sepia), chart line, file-match note, the selected filter, links, the flat "+" button |
| `brand-foreground` | `#ffffff` | `#04131d` | `#ffffff` | Text and icons on a brand fill |
| `brand-soft` | `#e0f2fe` | `#0b2a3c` | `#d9e4df` | Magnet strip, soft badge background, drop overlay |
| `success` | `#15803d` | `#4ade80` | `#2d6a3e` | Seeding progress and the "Seeding" badge (green, so seeding never looks like downloading) |
| `warning` | `#aa5409` | `#f6ae31` | `#8f4406` | Stalled progress, warning text |
| `warning-soft` | `#fef3dc` | `#342514` | `#f6e0ae` | Warning banner background |
| `destructive` | `#ca2121` | `#bb2b2b` | `#b3261e` | Destructive button fill, error progress |
| `destructive-text` | `#ca2121` | `#f87272` | `#a8201a` | Error text |
| `destructive-soft` | `#fee1e1` | `#391818` | `#f3d3c4` | Error banner background |

Progress bars always run on a neutral track (`secondary`, a little darker), never on a tinted one.

Other rules:

- Font: Geist, 14 px body, 12 px for secondary lines, 16 px semibold for titles. Geist uses the SIL Open Font License. Bundle the font files as a Qt resource and include the licence text. Fall back to Segoe UI on Windows and the system font on Linux.
- Numbers that change use tabular figures, so the text does not jump.
- Buttons and inputs are pills: fully round ends, 40 px high, or 32 px high for the small size. Icon buttons are 40 px circles. Icon-only buttons draw their icon in `foreground`, not in the muted colour, so they never look faint.
- The list card has an 18 px corner radius. The details pane has 24 px. File rows have 10 px.
- Spacing steps are 4, 8, 12, 16 and 20 px. The window padding is 20 px.
- Progress bars are 6 px high in rows and 4 px high in the mini view, with round ends.
- No emoji. No gradients, except the soft fill under the line of the speed graph. No drop shadows, except a soft one under the floating "+" button and its actions, menus, dialogs and the toast.
- Every control must show the focus ring when reached with the keyboard.
- Text contrast must stay at 4.5 to 1 or better in both themes.
- Draw icons as simple 16 px line icons, 1.5 px stroke, in the current text colour. Reuse icons already in `src/icons/` when they fit.

Writing rules for every string:

- Sentence case. No title case, no full stop in buttons and labels.
- Buttons start with a verb: "Add torrent", "Open folder", "Remove and delete files".
- Status lines are facts joined with a middle dot: "64% of 5.8 GB · 3.2 MB/s · 16 min left".
- An error says what happened and what to do next.
- Use plain words. Write "Check files again", not "Force recheck".

## 7. Main window

Default size 1280 by 800. Minimum size 720 by 480. Remember size, position, view, sort and the open tab between runs.

### 7.1 Header

From left to right:

1. The name "sTorrent".
1. One box that searches and also accepts magnet links. Placeholder: "Search torrents and files, or paste a magnet link".
1. A two-part switch labelled "View": "List" and "Table".
1. A three-dot menu "More" with: "Settings" (Ctrl+,), "Mini view" (Ctrl+M), a separator, "Add trackers to all torrents", "Open default download folder", a separator, "About sTorrent", "Exit". Every item has a leading line icon: a gear, a small window, a plus, a folder, an info circle and a log-out arrow.

The header has no add or share buttons. They live in the floating button, section 7.1.1.

### 7.1.1 Floating "+" button

One way to add or share, always in the same place.

- A round button, 56 px, in the `brand` colour with a white "+" (`brand-foreground`) and a soft shadow. It floats over the bottom right corner of the list column, 24 px from its right and bottom edges, so it never covers the details pane. Its accessible name and tooltip are "Add or share".
- While the list has no torrents at all, the button is extended: a 56 px high pill with the "+" and the text "Add or share". It is the only call to action of the empty list.
- A click, Enter or Space opens three actions stacked above the button, right-aligned, over a light veil that covers the window. From the top: "Share a folder" and "Share a file" (outline pills with the folder and file icons), then, next to the button, "Add torrent": a larger 48 px pill in the `brand` colour with the "+" icon, so it is clear which action adds and which ones share.
- While the actions are shown, the button shows "×". A click outside, Esc, or choosing an action closes them. Arrow keys and Tab move between the three; Enter chooses one. The focus starts on "Add torrent" and goes back to the button when the actions close.
- "Add torrent" opens the Add torrent dialog. The share actions open the file or folder picker of section 7.15.
- When the list card reaches down to the button, the card gets 88 px of room under its last row, so the button never covers the buttons of a row.

### 7.2 Search and quick add

- Typing filters the list on every key press. A torrent matches when its name contains the text, or when the name of any file inside it contains the text. Ignore case.
- When a torrent matches only through a file, show a third line in its row in the brand colour: "File match: bbb_soundtrack.flac". With more than one file: "File match: bbb_soundtrack.flac and 2 more".
- Cache lower-case file names per torrent. Do not walk every file list on every key press.
- When the text is a full magnet link, do not filter. Show a strip under the header: "Magnet link found. Add it to your downloads?" with the buttons "Add now" and "Choose files first". "Add now" adds it with the default folder and all files, clears the box, and shows the toast "Torrent added" with "Saving to D:\Downloads". "Choose files first" opens the Add torrent dialog with the link filled in.
- When the text starts with "magnet" but is not a full link, show an error under the header. Title: "This magnet link is incomplete". Text: "It should start with magnet:?xt=urn:btih: followed by the hash. Copy the link again."
- Ctrl+V with focus anywhere in the window, when the clipboard holds a magnet link, puts the link in the box.

### 7.3 Filter row

- Chips with counts: "All", "Downloading", "Seeding", "Paused", "Errors". Stalled torrents count as downloading. Hide a chip when its count is zero, except "All" and the chip that is selected.
- On the right: total speed, for example "5.3 MB/s down · 672 KB/s up". When there is no connection, show "Offline".
- Then "Sort by" with a drop-down and one button that shows and flips the order.

Sort fields and the words on the order button:

| Field | First order | Order button |
| --- | --- | --- |
| Date added (default) | Newest first | "Newest first" or "Oldest first" |
| Name | A to Z | "A to Z" or "Z to A" |
| Size | Largest first | "Largest first" or "Smallest first" |
| Progress | Highest first | "Highest first" or "Lowest first" |
| Status | A to Z | "A to Z" or "Z to A" |
| Download speed | Highest first | "Highest first" or "Lowest first" |
| Upload speed | Highest first | "Highest first" or "Lowest first" |
| Ratio | Highest first | "Highest first" or "Lowest first" |

The list view and the table view share one sort. A click on a table heading changes the same sort, and the drop-down follows it.
Hide the sort controls when there are fewer than two torrents.

### 7.4 List view

Each row has, from left to right:

1. A checkbox for multi-select.
1. The name (one line, cut with an ellipsis), then the status line, then the optional file-match line, then a progress bar.
1. An icon button to pause or resume.
1. An icon button to open the download folder.
1. A three-dot button that opens the same menu as a right-click.

A click on the name opens the details pane for that torrent. A second click closes it. The open row has the `accent` background.

Status lines, exactly:

| State | Status line | Bar colour |
| --- | --- | --- |
| Downloading | "64% of 5.8 GB · 3.2 MB/s · 16 min left" | `brand` |
| Seeding | "Seeding, 702 MB · ratio 1.42 · 420 KB/s up" | `success` |
| Paused, not finished | "Paused at 30% of 1.3 GB" | Grey |
| Paused, finished | "Paused, finished · 362 MB" | Grey |
| Stalled | "Stalled at 12% of 4.4 GB · no seeds right now" | `warning` |
| Error | "Error: files are missing from E:\Media" in `destructive-text` | `destructive` |
| No connection | "Waiting for a connection · 64% of 5.8 GB" | As before |
| Checking | "Checking files · 40%" | `brand` |
| Getting details of a magnet | "Getting torrent details" | `brand`, moving |
| Queued | "Waiting for its turn · 0% of 1.3 GB" | Grey |

Sizes use KB, MB and GB with one decimal from 1 GB up. Time left uses "min left" under one hour and "h left" from one hour.

### 7.5 Table view

Columns: Name, Size, Progress, Status, Down, Up, Time left, Ratio.
The first column has a checkbox. Shift and Ctrl clicks select ranges and single rows. A click on a row opens the details pane.
All columns except Time left sort when the heading is clicked. Use compact rows.

### 7.6 Selecting several torrents

- Ticking one or more rows shows a bar above the list: "3 torrents selected" with the buttons "Pause", "Resume", "Remove" and "Clear selection".
- The selection is the same in the list view and the table view.
- "Remove" opens the Remove dialog for all of them.
- Toasts: "3 paused", "3 resumed", "3 torrents removed".

### 7.7 Right-click menus

Every menu action must also be reachable from a visible button.

Every item has a leading line icon in the text colour.

A torrent:

1. "Pause" or "Resume" (pause or play icon)
1. "Open download folder" (folder)
1. "Copy magnet link" (link)
1. "Share" (upload)
1. "Copy name" (copy)
1. Separator
1. "Move to another folder" (folder with a plus)
1. "Add trackers" (plus)
1. "Check files again" (refresh)
1. Separator
1. "Remove" (trash), in the destructive colour

Several selected torrents: "Pause 3 torrents", "Resume 3 torrents", separator, "Move to another folder", "Add trackers", "Check files again", separator, "Remove 3 torrents".

A file in the Files tab: "Open file" (disabled until the file is complete), "Open folder" with the hint "With this file selected", "Copy name", separator, then a group "Download" with one choice of "Skip this file", "Normal", "High", "First".

### 7.8 Details pane

The pane is on the right, 360 to 420 px wide. It must be short. This was an explicit request from the owner.

- The pane itself never scrolls. It stays in place while the torrent list scrolls.
- Only the list inside a tab scrolls, and only when it has more rows than fit.
- With the Overview tab open, the whole pane fits in about 560 px of height.

Top part, always visible:

1. The torrent name, wrapped, and on the same row, at the top right, three round icon buttons: "Open folder", "Pause" or "Resume", and "Close details". Each has a tooltip and an accessible name.
1. A state badge ("Downloading", "Seeding" in green, "Paused", "Stalled", "Error") and the status line, across the full width.
1. Only when there is a problem, a compact banner. For an error: "Files are missing" with the text from the engine and what to do. For stalled: "Waiting for seeds" with "No seeds are online right now. The download continues when one appears."
1. Only when there is a problem, the pill "Check files again" under the banner.
1. Four tabs: "Overview", "Files", "Peers", "Trackers". Overview opens first.

Overview tab:

- A two-column list: Save to, Size ("1.2 GB of 1.2 GB selected"), Added, Ratio, Seeds, Peers.
- A graph "Speed, last minute" with two lines, Download and Upload, about 130 px high. Hovering shows the value.
- When the torrent is not running, show this line in place of the graph: "The speed graph shows while the torrent is running."

Files tab:

- Hint line: "Untick a file to skip it. Pick a file for its folder and priority."
- One row per file: a checkbox (ticked means download), the name, a line such as "1.1 GB · 28% · 1.9 MB/s" or "57 MB · Done" or "10 KB · Skipped", and a small speed graph of the last minute for that file.
- A click on a file name opens that row in place. A second click closes it. Only one row is open at a time. The open row shows a thin progress bar, the full path, "Priority" with the choices "Normal", "High" and "First", and the buttons "Open folder" and "Open file".
- "Open folder" opens the folder with that file selected, at any time. Toast: "Folder opened, file selected".
- "Open file" is disabled until the file is complete.
- For torrents with folders, show the path relative to the torrent root as the name. Do not build a tree.
- The file list scrolls inside itself after about six rows.

Peers tab: one row per peer with address, client name and speed. Under the list: "Showing 3 of 14 connected peers." Show the 50 fastest at most. When there are none: "No peers while the torrent is not running." or, when stalled, "No peers yet. Still looking."

Trackers tab: one row per tracker with the address, a note ("Last contact 2 min ago", "Connection timed out. Next try in 14 min", "Waiting for its turn") and a badge ("Working", "Not working", "Not contacted yet", "Paused"). Under the list, the buttons "Add trackers" and "Add to all torrents". When there are none: "No trackers. This torrent finds peers through DHT only. Add trackers to find more."

### 7.9 Add torrent dialog

- Title "Add torrent". Text: "Paste a magnet link or choose .torrent files."
- A box "Paste a magnet link" and a button "Choose .torrent files".
- When the source is known, show "Save to" with the folder and a "Change" button, then "Files in this torrent" with one checkbox per file and its size.
- For a magnet link the file list needs the torrent details first. Show "Getting the file list" with a moving bar. The owner may confirm without waiting. In that case all files are downloaded.
- Confirm button text: "Paste a link to start" (disabled), then "Download 3 files, 6.1 GB". With nothing ticked: "Select something" (disabled).
- Error under the box: "This is not a full magnet link. It should start with magnet:?xt=urn:btih:".
- After adding: toast "Torrent added" with "Saving to D:\Downloads". The new torrent opens in the details pane.

Ctrl+O opens the system file picker for one or more `.torrent` files. One file opens this dialog. Several files are added at once with the default folder and all files, with the toast "3 torrents added".

Dropping `.torrent` files or magnet text anywhere on the window does the same. While dragging, cover the window with a dashed outline and "Drop to add 3 torrents" and "They start at once and save to D:\Downloads."

Register sTorrent in the installer as an optional handler for `.torrent` files and `magnet:` links. A link opened from the browser goes to the running instance and opens this dialog.

### 7.10 Remove dialog

- Title: "Remove this torrent?" or "Remove 3 torrents?".
- Text: "<name> leaves the list. The downloaded files stay on your disk." With several: "They leave the list. …".
- One checkbox, off by default: "Also delete the downloaded files" with the hint "Leave this off to keep the files on your disk."
- When it is ticked, the text ends with "The downloaded files are deleted from your disk. This cannot be undone." and the button reads "Remove and delete files".
- Buttons: "Cancel" and "Remove" in the destructive colour. Cancel has the default focus.
- Toast: "Torrent removed" with "Files kept on disk" or "Files deleted".

### 7.11 Add trackers dialog

- Title "Add trackers". Text: "Trackers help find more peers. These are added to <name>." or "… added to every torrent."
- A text area "Tracker addresses" with the hint "One address per line. They start with udp://, http://, https:// or wss://."
- A checkbox "Add to every torrent" with the hint "Also added to each torrent you add later."
- Error: "Line 2 is not a tracker address."
- Confirm button: "Type an address to start" (disabled), then "Add 2 trackers".
- For one torrent, call `Torrent::addTrackers()`.
- For every torrent, add to each existing torrent that is not private (`Torrent::isPrivate()`), and append to `Session::additionalTrackers()` with `setAddTrackersEnabled(true)`. Do not add an address twice.
- Toast: "2 trackers added" with "To every torrent, and to new ones" or "To <name>".

### 7.12 Settings dialog

Seven rows. Each row has a label, a hint, and one control. Nothing is saved until "Save settings" is pressed. "Cancel" drops the changes.

| Label | Hint | Control | Stored in |
| --- | --- | --- | --- |
| Theme | System follows your computer. | Four-part switch: "System", "Light", "Dark", "Sepia" | `MinimalUI/Theme` in the settings file |
| Start with Windows | sTorrent opens in the tray when you sign in. | Switch | `Preferences::setWinStartup()` |
| Keep the PC awake | No sleep while a download is running. | Switch | `Preferences::setPreventFromSuspendWhenDownloading()` |
| Download folder | The current folder | "Change" button | The session default save path |
| Connections, all torrents | The most peers sTorrent talks to at once. | Number, 1 to 2000, default 500 | `Session::setMaxConnections()` |
| Connections per torrent | The most peers for a single torrent. | Number, 1 to 2000, default 100 | `Session::setMaxConnectionsPerTorrent()` |
| When all downloads finish | See below | Drop-down | The shutdown preferences |

Choices for the last row: "Do nothing" (hint "sTorrent keeps seeding."), "Exit sTorrent" (hint "sTorrent closes itself."), "Put the PC to sleep" and "Shut down the PC" (hint for both: "You get 15 seconds to cancel first.").

Rules:

- The theme changes as soon as it is chosen, so the owner sees it. "Cancel" goes back to the theme from before.
- Sepia is a light theme on warm paper colours. Its text keeps the 4.5 to 1 contrast of the other themes.
- The per-torrent limit cannot be higher than the limit for all torrents. Lower it when needed and say so in the hint.
- The registry value for "Start with Windows" must use the name sTorrent and the path of the sTorrent executable. It must not touch the value that official qBittorrent uses. Start hidden in the tray when launched this way.
- On Linux the first row reads "Start when you sign in" and writes an autostart desktop file under the user's configuration folder.
- When all downloads finish and the choice is sleep or shut down, show a dialog: "All downloads finished", "The PC shuts down in 15 s, as set in Settings.", a bar that counts down, and the buttons "Cancel shutdown" and "Shut down now". The existing `ShutdownConfirmDialog` already has the timer. Restyle it or replace it, but keep the 15 seconds.
- The engine turns the shutdown choice off after it fires once. Keep that, and show "Do nothing" the next time Settings opens.
- Toast after saving: "Settings saved".

### 7.13 Toast, tray and closing

- A toast is one short title and an optional second line, at the bottom centre of the window, for about 2.6 seconds. A new toast replaces the old one.
- The tray icon menu has: "Open sTorrent", "Mini view", "Pause all", "Resume all", "Exit".
- Closing the main window with the X button hides it to the tray. The first time, show a tray message: "sTorrent is still running. Use Exit in the menu to close it." When no tray is available, closing the window exits.
- "Exit" asks nothing and exits cleanly.
- A second launch brings the first instance to the front.

### 7.14 Keyboard

| Keys | Action |
| --- | --- |
| Ctrl+F | Focus the search box |
| Ctrl+N | Add torrent (the same as "+", then "Add torrent") |
| Ctrl+O | Open .torrent files |
| Ctrl+A | Select all rows shown |
| Space | Pause or resume the selected rows |
| Delete | Remove the selected rows |
| Enter | Open the details of the focused row |
| Esc | Close the dialog, then the details pane, then clear the search |
| Ctrl+M | Switch to the mini view |
| Ctrl+, | Settings |
| Ctrl+Q | Exit |

### 7.15 Share files and folders

The owner can share their own files with a few clicks. sTorrent makes a torrent, starts seeding it, and gives a magnet link to send.

- Start points: "Share a file" and "Share a folder" in the actions of the floating "+" button (section 7.1.1), or dropping one file or folder that is not a .torrent file on the window ("Drop to share this folder").
- Step 1, "Share a folder" or "Share a file": the name, the number of files, the size and the parent folder. An optional "Trackers" box, one address per line, with the hint "You can leave this empty: the magnet link works without trackers." Buttons "Cancel" and "Share".
- Step 2: "Reading the files: 42%" and a progress bar. "Cancel" stops it.
- Step 3, "Ready to share": the magnet link in a read-only box, the button "Save .torrent file", and the buttons "Close" and "Copy magnet link". Toasts: "Sharing started", "Magnet link copied", "Torrent file saved".
- The torrent is made with the engine's `TorrentCreator` (hybrid v1 and v2 when libtorrent 2 is used), then added in seed mode with no share limits, so it keeps seeding.
- When the same files are already shared, say "Already shared" and show the link.
- Errors show in a red box in the dialog: the item no longer exists, the folder has no files, a tracker line is not valid, or the engine could not make the torrent.
- The row menu of every torrent has "Share". It opens step 3 for that torrent.

## 8. Mini view

A second small window that replaces the main window. The owner wants to see everything at a glance without controls.

- Size 380 by 360 px. Always on top. Resizable in height only. It remembers its position.
- Header: "sTorrent", a summary such as "2 downloading · 2 seeding · 1 error", a button "Back to the full window", and a button "Close to the tray".
- Body: one line per torrent with the name, a short state ("3.2 MB/s", "Seeding", "Paused", "Stalled", "Error") and a thin progress bar. The body scrolls.
- Footer: total download and upload speed.
- No other controls. No menus, no checkboxes, no search.
- Order: errors first, then downloading, then seeding, then paused.
- The window can be dragged by its header.

## 9. Empty and error states

Each state says what happened and what to do next. `States.dc.html` shows all of them.

| State | What to show |
| --- | --- |
| First run | "No torrents yet". "Click + to add a torrent or share your own files. You can also paste a magnet link in the search box, or drop .torrent files here." No buttons in the message: the extended "+" button ("Add or share") is the only call to action. |
| Search finds nothing | "Nothing matches". "No torrent or file name contains what you typed. Try fewer letters, or show all torrents." Button "Clear search and filters". |
| No connection | Banner "No connection". "Downloads and uploads resume when you are back online." Rows read "Waiting for a connection". |
| Files are missing | Row in error. Banner "Files are missing". "Reconnect the drive, then check the files again." Buttons "Check files again" and "Pick the folder". |
| No seeds | Banner "Waiting for seeds". Button "Add trackers". |
| Not enough disk space | Banner "D: is almost full". "This torrent needs 5.8 GB and D: has 3.7 GB free. It is paused until there is room." Buttons "Save somewhere else" and "Choose fewer files". Check free space before adding and when the engine reports a disk error. |
| Broken magnet link | The inline error from section 7.2. |
| Broken .torrent file | Banner "1 of 3 files could not be added". "holiday.torrent is damaged or is not a torrent file. The other 2 were added." |
| Already in the list | Banner "You already have this torrent". "Nothing was added twice. New trackers from the link were added to it." Button "Show it". |
| Tracker not working | The tracker row shows "Not working" and the reason. Under it: "Other trackers and DHT still find peers." |
| Shutdown after downloads | The countdown dialog from section 7.12. |

Never show a raw libtorrent error alone. Put a plain sentence first and the raw text after it in the muted colour.

## 10. Identity and licence

- Application name "sTorrent". Executable `storrent.exe` on Windows and `storrent` on Linux.
- Use a separate settings and data location, a separate single-instance key, a separate registry key, and a separate install folder (`%ProgramFiles%\sTorrent`). Start from `setApplicationName()`, `setOrganizationDomain()` and `setDesktopFileName()` in `src/app/application.cpp`, then search the code for other places where the old name is written by hand.
- Test this on a machine or profile that also has official qBittorrent installed. Neither app may change the other.
- The icon is `src/icons/storrent.svg` ("Graphite + blue"): a glossy rounded square tile with a graphite gradient (`#52525b` to `#050507`), a white "S" that flows into a download arrow, and a blue bar (`#38bdf8`) with a soft blue glow under it. It uses no SVG filters, because Qt SVG does not draw them. The tray uses a flat `#27272a` tile (`storrent-tray.svg`), and the 16 and 20 px images in the `.ico` files do too, because the gloss does not help at that size. The monochrome tray icons show only the "S" arrow and the bar. Do not use the qBittorrent logo as the sTorrent logo.
- The licence stays GPL. Keep every existing copyright header. Add the GPL header from `CODING_GUIDELINES.md` to each new file.
- "About sTorrent" shows the version, "Based on qBittorrent <version> and libtorrent <version>", the licence name, and a link to this fork's source code.
- Use a version such as `1.0.0` for sTorrent and keep the qBittorrent base version visible in About.
- The user agent and peer ID sent to peers and trackers stay the qBittorrent ones. Some trackers only allow known clients.

## 11. Packaging and continuous integration

- Add a new workflow `.github/workflows/storrent_release.yaml`. Do not break the existing workflows.
- Triggers: a manual run (`workflow_dispatch`) and a push of a tag that starts with `storrent-v`.
- Windows job: copy the steps from `ci_windows.yaml` (MSVC, vcpkg, Qt, libtorrent, NSIS). Use one libtorrent version, the newest 2.0.x in that file's matrix. Build Release, x64. Produce the setup EXE and the portable ZIP. Upload both as workflow artifacts. On a tag, also attach them to a GitHub release.
- Linux job: copy the steps from `ci_ubuntu.yaml` and its AppImage step. Upload the AppImage the same way.
- Copy `dist/windows/qbittorrent.nsi` and its include files to a new `dist/windows/storrent/` folder and change name, folder, registry keys, shortcuts and the uninstall entry there. Do not edit the installer translation files. English only is fine for the first version.
- The installer offers three ticks: a desktop shortcut, open `.torrent` files with sTorrent, open magnet links with sTorrent.
- The uninstaller asks whether to keep settings. Downloaded files are never deleted by the uninstaller.
- The portable ZIP contains the executable and its files and runs with settings beside the executable, using the existing `--profile` support.
- Workflows on a fork run only after the owner enables GitHub Actions on the fork. If you cannot start a run, say so in the final report and give the exact steps.

## 12. Repository rules

- Follow `CODING_GUIDELINES.md` exactly: naming, braces, includes order, `u"..."_s` string literals, and the header rules.
- Follow `.editorconfig`. The checks in `.pre-commit-config.yaml` must pass on the files you add.
- Do not edit `.ts` translation files.
- Do not open issues or pull requests on the upstream qBittorrent project, and do not write to its forum or bug tracker. `AGENTS.md` forbids it.
- Do not change engine behaviour in `src/base` unless a feature in this prompt cannot work without it. If you must, keep the change small and explain it in the final report.
- Do not add a new third-party library. Qt, Boost, libtorrent, OpenSSL and zlib are enough.
- Do not add telemetry, update checks to new servers, or any network call that qBittorrent does not already make. Turn the program update check off, because it would offer official qBittorrent builds.

## 13. Tests and checks

- Add unit tests under `test/` for the pure logic: status line text, size and time formatting, magnet link validation, tracker line validation, the search match on torrent and file names, and the sort order. Build with `-DTESTING=ON` and run them.
- Build on Linux in your own environment if Qt 6.6 or newer is available. Run the app with `--profile` pointing to a temporary folder so no real settings are touched.
- Use a small, legal, well-seeded torrent for a real download test, for example an Ubuntu or Debian image.
- Take screenshots of the main window in light and dark, the list view, the table view, each details tab, each dialog, the mini view, and three error states. Compare them with the prototype by eye and fix what differs.
- Check keyboard use: reach every control with Tab, see the focus ring, and run every shortcut from section 7.14.
- Check at 100%, 125% and 150% Windows display scaling if you can.
- If you cannot run something, do not claim that it works. Say that it was not tested.

## 14. Order of work

1. Read the files in section 2. Write nothing yet.
1. Make the minimal window start, empty, with the theme. Add the `--classic-ui` flag. Build.
1. List view with live data, status lines and progress.
1. Pause, resume, remove, open folder, the row menu.
1. Search, filter chips, sort.
1. Table view and multi-select with the selection bar.
1. Details pane: Overview with the speed graph, Files with per-file speed and priority, Peers, Trackers.
1. Add torrent dialog, quick add from the search box, open files, drag and drop.
1. Add trackers, for one torrent and for all.
1. Settings and the shutdown countdown.
1. Mini view, tray, closing behaviour.
1. Empty and error states.
1. Identity change, icon, About.
1. Installer, portable ZIP, AppImage, release workflow.
1. Tests, screenshots, final clean-up.

Commit after each step with a clear message. Keep the build green after each step.

## 15. Done means

- [ ] The setup EXE installs on Windows 10 and 11 x64, starts sTorrent, and uninstalls cleanly.
- [ ] The portable ZIP runs without installing.
- [ ] The AppImage starts on a current Ubuntu.
- [ ] sTorrent and official qBittorrent run side by side with separate settings and torrents.
- [ ] A magnet link can be added in three ways: the search box, the dialog, and a click in the browser.
- [ ] One or several `.torrent` files can be added by button and by drag and drop.
- [ ] Files can be skipped and given priority, before and after adding.
- [ ] Search finds torrents by torrent name and by file name.
- [ ] The list can be filtered and sorted, and the sort is shared with the table view.
- [ ] Several torrents can be paused, resumed and removed together, with the choice to delete files.
- [ ] The details pane shows the speed graph, per-file speed, peers and trackers, and it does not scroll as a whole.
- [ ] A folder can be opened for a torrent and for a single file with that file selected.
- [ ] Trackers can be added to one torrent and to all torrents.
- [ ] Settings work: start with Windows, keep awake, download folder, both connection limits, action when downloads finish with a 15 second cancel.
- [ ] The mini view shows every torrent and has only scroll, back to full window, and close.
- [ ] Every state in section 9 can be reached and reads as written.
- [ ] Light and dark themes both work and follow the system.
- [ ] The classic interface still starts with `--classic-ui`.
- [ ] Unit tests pass. The existing CI workflows still pass.
- [ ] No `.ts` file changed. No upstream issue or pull request was created.

## 16. Final report

End with a short report in plain English:

1. What works and how you checked it. Say "tested by running", "tested by unit test" or "not tested" for each line in section 15.
1. Where the installers are: workflow run links and artifact names.
1. What you changed in existing files, file by file, and why.
1. What you could not do and what the owner must do by hand, for example enabling GitHub Actions on the fork or clicking through SmartScreen.
1. Known gaps compared with the prototype.

Do not hide failures. A clear "this part is not done" is better than a wrong "done".
