<p align="center">
  <img src="src/icons/storrent.svg" width="112" height="112" alt="sTorrent logo">
</p>

<h1 align="center">sTorrent</h1>

<p align="center">
  <b>A calm, simple BitTorrent client for Windows and Android.</b><br>
  The trusted qBittorrent engine, with only the parts you use every day.
</p>

<p align="center">
  <img alt="Version 1.0.0" src="https://img.shields.io/badge/version-1.0.0-0369a1">
  <img alt="Windows 10 and 11" src="https://img.shields.io/badge/Windows-10%20%7C%2011-18181b">
  <img alt="Android 9 and later" src="https://img.shields.io/badge/Android-9%2B-18181b">
  <a href="COPYING"><img alt="Licence: GPL" src="https://img.shields.io/badge/licence-GPL--2.0%2B-52525b"></a>
</p>

<p align="center">
  <a href="#download">Download</a> ·
  <a href="#features">Features</a> ·
  <a href="#screenshots">Screenshots</a> ·
  <a href="#questions">Questions</a> ·
  <a href="#build-from-source">Build</a>
</p>

<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="doc/storrent/hero-dark.png">
    <img src="doc/storrent/hero-light.png" width="900" alt="sTorrent on a Windows desktop and on an Android phone">
  </picture>
</p>

## Why sTorrent

Most torrent apps show you every setting at once. sTorrent shows a list of your torrents, one box to search or paste a magnet link,
and one button to add or share. Everything else is one tap away, and only when you need it.

Under the surface it is [qBittorrent]: the same libtorrent engine, the same speed and the same reliability.
sTorrent is a fork with a new interface. It is not made or supported by the qBittorrent team.

## Features

- **Add in one step.** Paste a magnet link into the search box, open `.torrent` files, or drop them on the window.
  Turn on "Add right away next time" to skip the Add screen: new torrents then start at once, with all files.
- **Pick the files you want.** Browse the folders of a torrent, untick what you do not need, and give files or whole
  folders a higher priority. If you clear everything by mistake, "Restore" brings your last choice back, and every
  change can be undone.
- **See what is happening.** Status, speed with ↓ and ↑ arrows, time left and a progress bar on every torrent.
  The details show a speed graph for the last minute, the last hour or since the torrent was added, plus peers
  and trackers. On tablets and on Windows, the overview stays above the Files, Peers and Trackers tabs.
- **Share your own files.** Choose files or a folder. sTorrent makes the torrent, starts seeding it, and gives you a magnet link to send.
- **Search everything.** One box finds torrents by name and by the names of the files inside them.
- **Four themes.** System, Light, Dark and Sepia, in graphite with a blue accent.
- **Made for each device.** A list or a table on Windows (choose and resize the columns), with a small mini view
  and a tray icon.
  On Android, a phone layout and a two-pane tablet layout, with a notification that shows your speeds.
- **Few settings.** Theme, download folder, connection limits, what to do when downloads finish,
  Wi-Fi only on Android, and start with Windows on the PC.

| | Windows | Android |
| --- | :---: | :---: |
| Download from magnet links and `.torrent` files | Yes | Yes |
| Choose files and folders, set priorities | Yes | Yes |
| Share files and folders as a new torrent | Yes | Yes |
| List view | Yes | Yes |
| Table view | Yes | No |
| Mini view and tray icon | Yes | No |
| Speeds in a notification | No | Yes |
| Wi-Fi only | No | Yes |
| Start with Windows, shut down the PC when done | Yes | No |
| Classic qBittorrent window (`--classic-ui`) | Yes | No |

## Screenshots

<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="doc/storrent/phones-dark.png">
    <img src="doc/storrent/phones-light.png" width="900" alt="sTorrent on Android: the torrent list, the details of a torrent, the files of a torrent, and sharing a folder">
  </picture>
</p>

<p align="center">
  <img src="doc/storrent/themes.png" width="900" alt="The same screen in the Light, Dark and Sepia themes">
</p>

<p align="center">
  <img src="doc/storrent/tablet-light.png" width="900" alt="sTorrent on an Android tablet, with the list and the details side by side">
</p>

## Download

Get the newest version from the [Releases page](https://github.com/kukrejakushagra/sTorrent/releases).
No version is published there yet. Until then, you can [build it yourself](#build-from-source).

| Platform | File | Notes |
| --- | --- | --- |
| Windows 10 and 11 (64-bit) | `sTorrent-<version>-windows-x64-setup.exe` | Installer with Start menu shortcut and optional file and magnet link associations |
| Windows 10 and 11 (64-bit) | `sTorrent-<version>-windows-x64-portable.zip` | No install. Settings stay in the `profile` folder next to the program |
| Android 9 and later | `sTorrent-<version>-android-arm64-v8a.apk` | For most phones |
| Android 9 and later | `sTorrent-<version>-android-universal.apk` | For any phone or tablet, but larger |

### Install on Windows

1. Run the setup file and follow the steps. sTorrent installs to `%ProgramFiles%\sTorrent`
   and keeps its own settings, so an installed qBittorrent is not touched.
2. The files are not code-signed yet. If Windows SmartScreen shows a warning, choose **More info**, then **Run anyway**.

To update, run the new setup file over the old version. Your torrents and settings stay.
If sTorrent is running, the setup asks you to close it from its tray icon first.

### Install on Android

1. Download the APK on your phone and open it.
2. If Android asks, allow your browser or file manager to install unknown apps.
3. On the first start, allow notifications so sTorrent can keep downloading in the background.

To update, install the new APK over the old one. An APK can only update an app that was signed with the same key.

## Questions

<details>
<summary><b>Is this qBittorrent?</b></summary>

It uses the qBittorrent engine on Windows and libtorrent (the library that qBittorrent is built on) on Android.
The interface is new. Report sTorrent problems here, not to the qBittorrent project.
</details>

<details>
<summary><b>Can I still use the classic qBittorrent window?</b></summary>

Yes, on Windows. Start `storrent.exe --classic-ui`.
</details>

<details>
<summary><b>Does sTorrent change my qBittorrent settings or torrents?</b></summary>

No. sTorrent has its own install folder, registry keys and settings folder (`%APPDATA%\sTorrent`).
</details>

<details>
<summary><b>A torrent is stuck with no peers. What can I do?</b></summary>

Open its menu and choose **Ask trackers for peers now**. sTorrent also asks on its own every few minutes.
Some torrents simply have nobody sharing them.
</details>

<details>
<summary><b>A torrent says its files are missing.</b></summary>

This happens when the download folder was moved or a drive is not connected. Reconnect the drive, then choose **Check files again**.
</details>

<details>
<summary><b>What does sTorrent send over the internet?</b></summary>

Only BitTorrent traffic: it talks to the trackers and peers of your torrents and to the DHT network.
sTorrent has no accounts, no ads and no analytics.
</details>

## Build from source

**Windows and Linux.** sTorrent builds like qBittorrent: CMake, Qt 6, libtorrent 2.0, Boost, OpenSSL and zlib. See [INSTALL].
The program is called `storrent`. The new interface is in [src/gui/minimal], and its version number is in [src/gui/minimal/storrentversion.h].
[dist/windows/storrent] has the installer script and explains how to make the setup file and the portable ZIP.

**Android.** The app is in [android/]: Kotlin, Jetpack Compose and libtorrent4j. It needs JDK 21 and the Android SDK.

```sh
cd android
./gradlew assembleDebug
```

[android/README.md] explains testing, signing and the permissions the app asks for.

**Releases.** [.github/workflows/storrent_release.yaml] builds the Windows packages and a Linux AppImage,
and [.github/workflows/storrent_android.yaml] builds and tests the Android APKs.
Push a tag that starts with `storrent-v` (for example `storrent-v1.0.0`) to make a GitHub release with all packages.

**Design.** [prototype/README.md] explains the interactive design prototype, and [prototype/BUILD_PROMPT.md] is the full specification:
every screen, the exact wording, the colours and the engine calls.

## Contributing

Bug reports and ideas are welcome in this repository's issues. Please include your platform, the sTorrent version
(Settings, then About sTorrent) and the steps that cause the problem.
Changes to the BitTorrent engine itself belong upstream in [qBittorrent].

## Credits and licence

sTorrent is free software under the GNU General Public License, version 2 or later, with the OpenSSL exception. See [COPYING].
It stands on the work of:

- [qBittorrent] and its contributors: the engine and the classic interface
- [libtorrent] by Arvid Norberg, and [libtorrent4j] for Android
- [Qt] and [Jetpack Compose]
- The [Geist] font by Vercel, under the SIL Open Font License
- The free [IP to Country Lite database] by [DB-IP], under [CC BY 4.0], to show the countries of peers

<details>
<summary><b>The original qBittorrent README</b></summary>

### About qBittorrent

qBittorrent is a [BitTorrent] client programmed in C++ / Qt that uses
[libtorrent] (sometimes called libtorrent-rasterbar) by Arvid Norberg.

It aims to be a good alternative to all other BitTorrent clients
out there. qBittorrent is fast, stable and provides Unicode
support as well as many features.

The free [IP to Country Lite database] by [DB-IP] is used for resolving the countries of peers.
The database is licensed under the [Creative Commons Attribution 4.0 International License].

[BitTorrent]: https://en.wikipedia.org/wiki/BitTorrent
[Creative Commons Attribution 4.0 International License]: https://creativecommons.org/licenses/by/4.0/

### Installation

Refer to the [INSTALL] file.


### License

Refer to the [COPYING] file.


### PGP Public Key

Starting from v3.3.4 all source tarballs and binaries are signed. \
The key currently used is 4096R/[5B7CC9A2](https://pgp.mit.edu/pks/lookup?op=get&search=0x6E4A2D025B7CC9A2) with fingerprint `D8F3DA77AAC6741053599C136E4A2D025B7CC9A2`. \
You can also [download it](https://github.com/qbittorrent/qBittorrent/raw/master/5B7CC9A2.asc). \
**PREVIOUSLY** the following key was used to sign the v3.3.4 source tarballs and v3.3.4 Windows installer **only**: 4096R/[520EC6F6](https://pgp.mit.edu/pks/lookup?op=get&search=0xA1ACCAE4520EC6F6) with fingerprint `F4A5FD201B117B1C2AB590E2A1ACCAE4520EC6F6`.

### Misc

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

</details>

[.github/workflows/storrent_android.yaml]: .github/workflows/storrent_android.yaml
[.github/workflows/storrent_release.yaml]: .github/workflows/storrent_release.yaml
[android/]: android
[android/README.md]: android/README.md
[CC BY 4.0]: https://creativecommons.org/licenses/by/4.0/
[COPYING]: COPYING
[DB-IP]: https://db-ip.com/
[dist/windows/storrent]: dist/windows/storrent
[Geist]: https://vercel.com/font
[INSTALL]: INSTALL
[IP to Country Lite database]: https://db-ip.com/db/download/ip-to-country-lite
[Jetpack Compose]: https://developer.android.com/compose
[libtorrent]: https://libtorrent.org/
[libtorrent4j]: https://github.com/aldenml/libtorrent4j
[prototype/BUILD_PROMPT.md]: prototype/BUILD_PROMPT.md
[prototype/README.md]: prototype/README.md
[qBittorrent]: https://www.qbittorrent.org
[Qt]: https://www.qt.io/
[src/gui/minimal]: src/gui/minimal
[src/gui/minimal/storrentversion.h]: src/gui/minimal/storrentversion.h
