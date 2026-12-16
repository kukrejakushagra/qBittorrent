# Research prompt: sTorrent for Android

This prompt starts the research for an Android version of sTorrent. Give it to research agents as it is.
Each agent answers one part (A, B or C) and writes its findings in the format at the end.

## Background

sTorrent is a minimal interface on top of the qBittorrent engine, built in this repository
(`kukrejakushagra/qBittorrent`, branch `claude/dreamy-turing-yhq8or`). The desktop version is done:
C++ and Qt 6 Widgets in `src/gui/minimal/`, libtorrent 2.0 as the engine, a Windows setup EXE and a portable ZIP.
Read `README.md` (the sTorrent section) and `prototype/BUILD_PROMPT.md` for what sTorrent does and how it looks.

The owner now wants sTorrent on Android phones, from the same Git repository.
The owner names **Flud** (`com.delphicoder.flud` on Google Play) as the preferred reference for the Android
experience, but is open to whatever works. The owner does not know whether Flud is open source.

The Android app must feel like sTorrent: the same calm look (Kushagra Design System 2: solid surfaces,
teal accent `#0b7a6f`, Geist font), the same words, and the same features where they make sense on a phone:
add by magnet link or .torrent file, choose files, list with filters, search and sort, details with files,
peers and trackers, pause, resume, remove, share your own files and folders, four themes
(System, Light, Dark, Sepia), and a few settings.

## Rules for every agent

- Use primary sources: official documentation, source repositories, release notes, store pages.
  Give the link for every claim. Say when a claim is your own judgment.
- Do not copy code, images or text from closed-source apps. Flud is a reference for behaviour and flow only.
- Prefer facts that are true in 2026. Say when a source is old.
- Write in clear, plain English for non-native readers.

## Part A: Flud and other Android torrent apps (experience)

1. Is Flud open source? Who makes it, what licence, what engine (libtorrent or other)? Is a source repository public?
2. Describe Flud's experience as a user sees it: first start, main screen, tabs and filters, adding a torrent
   (magnet, file, browser intent), file selection, the details screen (status, files, peers, trackers, pieces),
   the notification while downloading, settings groups, themes, "Wi-Fi only", battery and power options,
   storage location, search, RSS, the torrent creator (sharing). Use the store page, the app's help or FAQ pages,
   and reviews or articles with screenshots.
3. List the open-source Android torrent clients that are alive in 2026 (for example LibreTorrent, and any others).
   For each: licence, engine, language and UI toolkit, last release, size of the APK, notable design choices.
4. Recommend which Flud behaviours sTorrent for Android should copy, which to leave out, and why.

## Part B: Technical approach (engine, UI toolkit, background work)

Compare at least these options and recommend one:

1. **Qt 6 for Android**, reusing the qBittorrent engine code in `src/base` and libtorrent built with the Android NDK.
   Can Qt Widgets work on a phone, or is Qt Quick (QML) needed? How big is the APK? How hard is it to build
   Boost, OpenSSL and libtorrent for Android? Can a Qt app run an Android foreground service?
2. **Native Android: Kotlin and Jetpack Compose with libtorrent4j** (the Java/JNI binding of libtorrent,
   on Maven Central). Which libtorrent version does the latest libtorrent4j ship, which ABIs, how big?
   How does LibreTorrent use it? Is the API enough for: magnet metadata, file priorities, peers, trackers,
   creating a torrent (sharing), seeding, and per-file progress?
3. **qBittorrent-nox on the phone with a web or native front end** (for example through Termux).
   Is this practical for normal users?

For the chosen option, also answer:

- Android background rules in 2026: foreground service types (`dataSync` and its time limits on Android 14
  and 15 and later), what a torrent app must use, notification rules, `POST_NOTIFICATIONS`,
  battery optimisation, Doze, and work while the screen is off.
- Storage: scoped storage, the Storage Access Framework, where downloads should go, how to share a folder
  or file the user picks, and `MANAGE_EXTERNAL_STORAGE` (allowed or not).
- Opening magnet links and .torrent files from a browser or a file manager (intent filters).
- Network rules: Wi-Fi only, metered networks, VPN-only binding if it is easy.
- Licence: what GPL-2.0-or-later (qBittorrent) and libtorrent (BSD) and libtorrent4j (MIT) mean for the Android app.

## Part C: Build, test and distribution in this environment

1. Can a release APK be built in a Linux container without Android Studio? List the exact steps:
   command-line tools, `sdkmanager` packages (platform, build-tools), the Gradle wrapper, the Android Gradle Plugin
   and Kotlin versions that work together in 2026, and the JDK version they need.
2. Can the app be tested without a device: Robolectric, Compose UI tests on the JVM, the emulator without KVM?
3. A GitHub Actions workflow that builds a signed or debug APK on every push. Which actions to use (pin by commit),
   how to keep a signing key secret, how to attach the APK to the existing `storrent-v*` release.
4. Distribution: Google Play's policy on torrent apps in 2026, F-Droid requirements, and plain sideloading
   (what the owner must do on the phone to install an APK from GitHub).
5. Where the Android project should live in this repository (for example `android/`), so that the desktop
   CMake build, the existing CI workflows and the `.gitignore` are not disturbed.

## Format of the findings

Write one Markdown section per question, in the order above:

- **Answer**: two to six sentences.
- **Evidence**: links, each with one line on what it shows.
- **Risk or doubt**: what may be wrong or out of date.

End with **Recommendation** (one paragraph) and **Open questions for the owner** (a short list).
