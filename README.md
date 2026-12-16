# qBittorrent - A BitTorrent client in Qt

[![GitHub Actions CI Status](https://github.com/qbittorrent/qBittorrent/actions/workflows/ci_ubuntu.yaml/badge.svg)](https://github.com/qbittorrent/qBittorrent/actions)

## sTorrent: a minimal interface (this fork)

This repository is a personal fork of qBittorrent. Its goal is **sTorrent**: a small, calm interface on top of the unchanged qBittorrent engine, for everyday use on a Windows PC and on Android phones. \
sTorrent is not part of the qBittorrent project and is not supported by it. Do not report sTorrent problems to qBittorrent.

**Status: version 1.0.0 is built for Windows and Android.** On Windows the minimal interface is the default window. \
The classic qBittorrent window is still there: start the program with `--classic-ui`.

What the minimal interface has:

* One box to search torrent names and file names, or to paste a magnet link
* Quick add from a magnet link, from one or more `.torrent` files, or by drag and drop
* A list view and a table view with filters and sorting
* Multi-select with pause, resume and remove, with an optional deletion of the downloaded files
* A short details pane: speed graph, files with speed and priority per file, peers, trackers
* Open the folder of a torrent, or of a single file with that file selected
* Add trackers to one torrent or to all torrents
* A mini view that shows everything in a small box
* Share your own files or folders: sTorrent makes the torrent, starts seeding it, and gives you the magnet link
* Four themes: System, Light, Dark and Sepia
* A few settings: theme, start with Windows, connection limits, shut down the PC when downloads finish

Packages:

| Platform | Package | State |
| --- | --- | --- |
| Windows 10 and 11, x64 | Setup EXE and portable ZIP | Built and tested under Wine. Not yet tested on a real Windows PC. |
| Linux x86_64 | AppImage | Built by the release workflow. Not tested yet. |
| Android 9 and later | APK (arm64-v8a for most phones, armeabi-v7a, x86_64, universal) | Built, with JVM tests and screenshot tests. Not yet tested on a real phone. |
| macOS | None | Not planned |

Install on Windows:

* Setup EXE: run it and follow the steps. It installs to `%ProgramFiles%\sTorrent` with its own registry keys and its own settings folder, so an installed qBittorrent is not touched. \
  Shortcuts and the `.torrent` and magnet link associations are optional. The uninstaller asks whether to keep the settings and never removes downloaded files.
* Portable ZIP: unpack it anywhere and start `storrent.exe`. All settings stay in the `profile` folder beside the program.
* The packages are not code-signed. On the first start, Windows SmartScreen can show a warning: choose "More info", then "Run anyway".

Install on Android:

* Download `sTorrent-<version>-android-arm64-v8a.apk` (most phones) or the universal APK, allow "Install unknown apps" for your browser or file manager, and open the APK.
* The Android app is a separate program in [android/]: Kotlin, Jetpack Compose and libtorrent4j. It has the same look, words and themes as the desktop app.
  See [android/README.md] for building, testing, signing and the permissions it asks for.

Build from source:

* sTorrent builds like qBittorrent (CMake, Qt 6, libtorrent 2.0, Boost, OpenSSL, zlib). See [INSTALL]. The program file is named `storrent`.
* The new interface is in [src/gui/minimal]. Its version number is in [src/gui/minimal/storrentversion.h].
* [dist/windows/storrent] holds the installer script and explains how to make the setup EXE and the portable copy.

Make a release:

* [.github/workflows/storrent_release.yaml] builds the Windows packages (with MSVC) and the Linux AppImage on GitHub Actions. \
  [.github/workflows/storrent_android.yaml] builds and tests the Android APKs on every push that changes `android/`. \
  It runs on every push that changes the program. To download the packages, open the "Actions" tab of the repository, open the latest "sTorrent - Release" run, and look under "Artifacts".
* You can also start it by hand ("Run workflow", after the workflow file is on the default branch), or push a tag that starts with `storrent-v`, for example `storrent-v1.0.0`. \
  A tag also creates a GitHub release with the packages, the Android APKs included.

Where to look:

* [prototype/README.md] explains the design prototype and how to view it.
* [prototype/BUILD_PROMPT.md] is the full build specification: every screen, the exact wording, the engine calls, the installers, and the checks.
* [prototype/minimal-ui/canvas] holds the source of the design canvas.
* [prototype/android/RESEARCH_FINDINGS.md] and [prototype/android/ANDROID_BUILD_PROMPT.md] explain the Android choices and specification.

The rest of this file is the README of qBittorrent itself.

[.github/workflows/storrent_android.yaml]: .github/workflows/storrent_android.yaml
[.github/workflows/storrent_release.yaml]: .github/workflows/storrent_release.yaml
[android/]: android
[android/README.md]: android/README.md
[dist/windows/storrent]: dist/windows/storrent
[prototype/android/ANDROID_BUILD_PROMPT.md]: prototype/android/ANDROID_BUILD_PROMPT.md
[prototype/android/RESEARCH_FINDINGS.md]: prototype/android/RESEARCH_FINDINGS.md
[prototype/BUILD_PROMPT.md]: prototype/BUILD_PROMPT.md
[prototype/minimal-ui/canvas]: prototype/minimal-ui/canvas
[prototype/README.md]: prototype/README.md
[src/gui/minimal]: src/gui/minimal
[src/gui/minimal/storrentversion.h]: src/gui/minimal/storrentversion.h

## About qBittorrent

qBittorrent is a [BitTorrent] client programmed in C++ / Qt that uses
[libtorrent] (sometimes called libtorrent-rasterbar) by Arvid Norberg.

It aims to be a good alternative to all other BitTorrent clients
out there. qBittorrent is fast, stable and provides Unicode
support as well as many features.

The free [IP to Country Lite database] by [DB-IP] is used for resolving the countries of peers.
The database is licensed under the [Creative Commons Attribution 4.0 International License].

[BitTorrent]: https://en.wikipedia.org/wiki/BitTorrent
[Creative Commons Attribution 4.0 International License]: https://creativecommons.org/licenses/by/4.0/
[DB-IP]: https://db-ip.com/
[IP to Country Lite database]: https://db-ip.com/db/download/ip-to-country-lite
[libtorrent]: https://libtorrent.org/

## Installation

Refer to the [INSTALL] file.

[INSTALL]: INSTALL

## License

Refer to the [COPYING] file.

[COPYING]: COPYING

## PGP Public Key

Starting from v3.3.4 all source tarballs and binaries are signed. \
The key currently used is 4096R/[5B7CC9A2](https://pgp.mit.edu/pks/lookup?op=get&search=0x6E4A2D025B7CC9A2) with fingerprint `D8F3DA77AAC6741053599C136E4A2D025B7CC9A2`. \
You can also [download it](https://github.com/qbittorrent/qBittorrent/raw/master/5B7CC9A2.asc). \
**PREVIOUSLY** the following key was used to sign the v3.3.4 source tarballs and v3.3.4 Windows installer **only**: 4096R/[520EC6F6](https://pgp.mit.edu/pks/lookup?op=get&search=0xA1ACCAE4520EC6F6) with fingerprint `F4A5FD201B117B1C2AB590E2A1ACCAE4520EC6F6`.

## Misc

For more information please visit:
<https://www.qbittorrent.org>

Check out our wiki at:
<https://wiki.qbittorrent.org>

Use the forum for troubleshooting before reporting bugs:
<https://forum.qbittorrent.org>

Please report any bug (or feature request) to:
<https://bugs.qbittorrent.org>

Official IRC channel:
[#qbittorrent on irc.libera.chat](ircs://irc.libera.chat:6697/qbittorrent)

-----------------------------------------------------

sledgehammer999 \<<sledgehammer999@qbittorrent.org>\>
