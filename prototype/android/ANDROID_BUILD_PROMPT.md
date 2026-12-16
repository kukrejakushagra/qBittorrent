# Build prompt: sTorrent for Android

This is the specification for the Android app. It follows from the research in `RESEARCH_PROMPT.md`;
the decisions and their reasons are in `RESEARCH_FINDINGS.md`. The desktop specification is
`prototype/BUILD_PROMPT.md`. Its words, states and rules apply here too, unless this file says otherwise.

## 1. Decisions that are already made

| Topic | Decision |
| --- | --- |
| Toolkit | Kotlin and Jetpack Compose, one activity, no Fragments |
| Engine | libtorrent4j 2.1.0-39 (libtorrent 2.1), from Maven Central |
| Folder | `android/` at the top of this repository, its own Gradle build. The desktop build does not see it |
| Application ID | `io.github.kukrejakushagra.storrent` |
| Android versions | minSdk 28 (Android 9, needed by libtorrent4j), targetSdk 37, compileSdk 37.2 |
| CPU types | arm64-v8a, armeabi-v7a, x86_64, and one universal APK |
| Versions | JDK 21, Gradle 9.8.2, AGP 9.5.3 with built-in Kotlin, Kotlin 2.5.0, Compose BOM 2026.12.00 |
| Version name | The desktop `STORRENT_VERSION` from `src/gui/minimal/storrentversion.h` |
| Licence | GPL-2.0-or-later, the same as the rest of the repository |
| Background work | One foreground service of type `specialUse` (and `dataSync` on Android 13 and lower) |
| Downloads | `Download/sTorrent` by default. Other folders and sharing without a copy need the optional "All files access" |
| Distribution | APK from GitHub releases first. No Google Play work in this version |
| Look | The desktop tokens (purple brand colour for downloading, green for seeding), the Geist font and the four themes System, Light, Dark and Sepia |
| Logo | `src/icons/storrent.svg`: a glossy graphite tile with a white "S" that flows into a download arrow over a glowing blue bar |
| Reference | Flud for the flow (closed source: ideas only, nothing copied); LibreTorrent shows the engine use |

## 2. Architecture

- `engine/Engine.kt` is the contract. Screens use only these types. `LibtorrentEngine` implements it with
  libtorrent4j. `FakeEngine` implements it with fixed demo data for tests and screenshots.
- `AppGraph` holds the one engine and the `SettingsStore`. `StorrentApp` installs the real ones. Tests
  install fakes before they start.
- `service/TorrentService` is a foreground service. It runs while at least one torrent downloads or seeds.
  It holds a partial wake lock only while something transfers, watches the network for "Wi-Fi only", and
  shows the progress notification.
- `system/` holds the Android glue: `Storage` (folders, free space, picked items to real paths),
  `FileOpener` (open a file or folder, the share sheet) and `IncomingIntent` (magnet links and .torrent files).
- `util/Format.kt` holds every text rule from `src/gui/minimal/minimalutils.cpp`, ported to Kotlin with tests.
- `ui/` holds the screens. `ui/common` has the buttons, bars, banners, icons and the toast.

## 3. Screens

### 3.1 Main screen

- Top bar: "sTorrent" and "More" with "Settings", "Pause all", "Resume all", "About sTorrent" and "Exit".
  It has no add or share button.
- A floating button in the bottom right corner (brand colour, "+") is the one place to add a torrent or
  share files. A tap opens three actions above it: "Add torrent" (a large filled brand pill, nearest to
  the button), "Share a file" and "Share a folder" (smaller outlined pills). The "+" turns into a close
  icon; a tap outside or Back closes the actions. While the list is empty, the button shows the words
  "Add or share". It is hidden while torrents are selected.
- A search box "Search or paste a magnet link". Pasting a full magnet link opens the Add sheet with it.
  Search matches torrent names, then file names, with the note "File match: a.flac and 2 more".
- Filter chips with counts: "All", "Downloading", "Seeding", "Paused", "Errors", the same rules as the desktop.
  The chips scroll sideways. Under them: the speed line ("5.3 MB/s down · 672 KB/s up" or "Offline") and
  "Sort by" (a menu with the eight desktop fields and the order button text). Sort is hidden with fewer than two torrents.
- Network banner: "Paused: not on Wi-Fi" with "Downloads continue when you connect to Wi-Fi." and the button
  "Use mobile data" (turns "Wi-Fi only" off). With no network: "No connection" and
  "Downloads and uploads resume when you are back online."
- One card per torrent: the name, the status line (desktop section 7.4, word for word), the file-match line,
  and a progress bar in the state colour. On the right, a pause or resume icon button and a "More" button.
- A tap opens the details. A long press starts selection. Then taps add or remove rows, and the top bar
  reads "3 torrents selected" with "Pause", "Resume", "Remove" and a close button. Back clears the selection.
- Every menu item has a leading line icon. The "More" icon is three solid dots in the text colour.
- The torrent menu: "Pause" or "Resume", "Open folder", "Copy magnet link", "Send magnet link",
  "Share", "Copy name", "Add trackers", "Check files again", and "Remove" in the destructive colour.
- Empty list: "No torrents yet" and "Tap the button 'Add or share' to add a torrent or share your own files.
  You can also paste a magnet link in the search box, or open one from your browser." It has no buttons:
  the floating button is the only call to action.
- Nothing found: "Nothing matches" with the desktop text and "Clear search and filters".
- On screens 840 dp wide or more, the details show on the right of the list (about 400 dp), as on the desktop.

### 3.2 Details

Phones show the details as a full screen with a back button. The content follows desktop section 7.8:
the name with the icon buttons "Open folder" and "Pause" or "Resume" at its top right (and "Close details"
in the side pane), the state badge and the status line, a banner only when there is a problem with the
button "Check files again", and four tabs "Overview", "Files", "Peers", "Trackers".

- Overview: Save to, Size ("1.2 GB of 1.2 GB selected"), Added, Ratio, Seeds, Peers, and the graph
  "Speed, last minute" with Download and Upload lines. When the torrent is not running:
  "The speed graph shows while the torrent is running."
- Files: the hint "Untick a file to skip it. Tap a file for its folder and priority." One row per file with a
  checkbox, the path relative to the torrent root, and "1.1 GB · 28%", "57 MB · Done" or "10 KB · Skipped".
  A tap opens the row in place: a thin bar, the full path, "Priority" with "Normal", "High", "First",
  and the buttons "Open folder" and "Open file" ("Open file" is disabled until the file is complete).
- Peers and Trackers: the desktop rows and empty texts. Trackers has "Add trackers" and "Add to all torrents".

### 3.3 Add torrent

A full-height sheet. Title "Add torrent", text "Paste a magnet link or choose .torrent files.", the box
"Paste a magnet link", the button "Choose .torrent files" (the system picker, several files allowed).

- When the source is known: "Save to" with the folder, the free space ("31.2 GB free") and "Change", then
  "Files in this torrent" with one checkbox per file and its size, and "Select all" or "Select none".
- A magnet link shows "Getting the file list" with a moving bar. The owner may confirm without waiting;
  then all files are downloaded ("Download all files").
- The confirm button: "Paste a link to start" (disabled), "Download 3 files, 6.1 GB", "Select something" (disabled).
- Not enough space: the warning "Not enough space" with "This torrent needs 5.8 GB and the phone has 3.7 GB free."
  The button still works.
- Errors under the box: "This is not a full magnet link. It should start with magnet:?xt=urn:btih:".
  A damaged file: "holiday.torrent is damaged or is not a torrent file."
- Already in the list: the banner "You already have this torrent" with "Nothing was added twice." and "Show it".
- After adding: the toast "Torrent added" with "Saving to Download/sTorrent". Several files at once are added
  with all their files and the toast "3 torrents added".
- A magnet link or .torrent file opened from another app opens this sheet. The app must run only once (`singleTask`).

### 3.4 Remove and Add trackers

The same dialogs, texts and toasts as desktop sections 7.10 and 7.11. "Also delete the downloaded files" is off by default.

### 3.5 Share files and folders

Desktop section 7.15, adapted:

- Start points: "Share a file" and "Share a folder" under the floating button, and "Share" in a torrent's menu (step 3).
- Android gives apps a picked item as a content address, not a path. Without "All files access", step 1 says
  "sTorrent copies this into its folder first, so other people can download it." and shows the size of the copy.
  With "All files access" the item is shared where it is.
- Step 1: the name, the number of files, the size, the optional "Trackers" box with the desktop hint, and
  "Cancel" and "Share". Step 2: "Copying: 42%" when needed, then "Reading the files: 42%", with "Cancel".
- Step 3, "Ready to share": the magnet link, and the buttons "Copy magnet link", "Send link" (the share sheet),
  "Save .torrent file" (the system save dialog) and "Close". Toasts: "Sharing started", "Magnet link copied",
  "Torrent file saved".
- "Already shared" when the same item is already in the list, and the errors from the desktop in a red box.

### 3.6 Settings

Changes apply at once (the Android habit), so there is no Save button.

| Row | Hint | Control |
| --- | --- | --- |
| Theme | System follows your phone. | "System", "Light", "Dark", "Sepia" |
| Download folder | The folder path and the free space | "Change" |
| Wi-Fi only | Pauses on mobile data and on metered Wi-Fi. | Switch, on by default |
| Connections, all torrents | The most peers sTorrent talks to at once. | Number, 1 to 2000, default 500 |
| Connections per torrent | The most peers for a single torrent. | Number, 1 to 2000, default 100 |
| When downloads finish | "Keep seeding" or "Stop sTorrent" | Two choices |
| All files access | Lets sTorrent save anywhere and share files without copying them. | "Allow" or "Allowed" |
| Run with the screen off | Android may slow sTorrent down to save battery. | "Open battery settings" |
| About sTorrent | Version, engine and licences | Opens About |

The per-torrent limit cannot be higher than the limit for all torrents, as on the desktop.

### 3.7 First start

One screen: "Welcome to sTorrent", "Download and share files with BitTorrent. Downloads go to the folder below.",
the folder with "Change", the "Wi-Fi only" switch, and "Get started". After "Get started" Android asks for
notifications (Android 13 and later) with the reason "To show download progress", and on Android 9 and 10
for storage. A "no" is fine: the app still works.

### 3.8 Notifications

- One ongoing notification while the service runs. Title like the mini view summary ("2 downloading · 1 seeding"),
  text the speed line, a progress bar when one torrent downloads. Buttons "Pause all" (or "Resume all") and "Exit".
  A tap opens the app.
- "Download finished" with the torrent name when a download completes, on by default, without sound.
  A tap opens its details.
- When "Wi-Fi only" pauses everything, the ongoing notification says "Paused: not on Wi-Fi".

## 4. Engine rules

- Keep the libtorrent defaults, except: connection limits from Settings, `enable_ip_notifier` off
  (Android 11 blocks it), and a stable peer ID prefix for sTorrent.
- Save resume data when a torrent finishes, when the app goes to the background, on "Exit" and every few minutes.
  After a restart, torrents come back without checking their files again.
- Shared torrents are hybrid v1 and v2 torrents, added in seed mode with no share limits.
- "Wi-Fi only" pauses the session when the default network is metered; it resumes when it is not.
- Never show a raw libtorrent error alone: a plain sentence first, the raw text after it in the muted colour.

## 5. Tests and checks

- Unit tests for every function in `Format.kt`, the settings store and intent parsing.
- Compose tests with Robolectric and `FakeEngine` for the main flows: add a magnet link, select and pause,
  remove with and without files, open the details tabs, share a folder, change the theme.
- Roborazzi screenshots of every screen in Light, Dark and Sepia, on a phone and on a tablet.
  The reference images are in `android/app/src/test/screenshots/` and are checked in CI.
- The engine is tested on the JVM with the desktop build of libtorrent4j where possible (make a torrent, load it).
- No emulator is used in this container (no KVM). Real devices are for the owner.

## 6. Done means

- `./gradlew assembleDebug assembleRelease testDebugUnitTest verifyRoborazziDebug` passes with no warnings.
- The GitHub workflow `storrent_android.yaml` builds and tests on every push to `android/**`, and a
  `storrent-v*` tag attaches the APKs to the release.
- `android/README.md` says how to build, test, install and sign.
