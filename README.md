# qBittorrent - A BitTorrent client in Qt

[![GitHub Actions CI Status](https://github.com/qbittorrent/qBittorrent/actions/workflows/ci_ubuntu.yaml/badge.svg)](https://github.com/qbittorrent/qBittorrent/actions)

## sTorrent: a minimal interface (this fork)

This repository is a personal fork of qBittorrent. Its goal is **sTorrent**: a small, calm interface on top of the unchanged qBittorrent engine, for everyday use on a Windows PC. \
sTorrent is not part of the qBittorrent project and is not supported by it. Do not report sTorrent problems to qBittorrent.

**Status: design stage.** The interface is designed and specified. The application and its installers are not built yet.

What the minimal interface has:

* One box to search torrent names and file names, or to paste a magnet link
* Quick add from a magnet link, from one or more `.torrent` files, or by drag and drop
* A list view and a table view with filters and sorting
* Multi-select with pause, resume and remove, with an optional deletion of the downloaded files
* A short details pane: speed graph, files with speed and priority per file, peers, trackers
* Open the folder of a torrent, or of a single file with that file selected
* Add trackers to one torrent or to all torrents
* A mini view that shows everything in a small box
* A few settings: start with Windows, connection limits, shut down the PC when downloads finish

Planned downloads:

| Platform | Package | Plan |
| --- | --- | --- |
| Windows 10 and 11, x64 | Setup EXE and portable ZIP | First target |
| Linux x86_64 | AppImage | Second target |
| Android | None | Not planned. qBittorrent has no Android port. |
| macOS | None | Not planned |

Where to look:

* [prototype/README.md] explains the design prototype and how to view it.
* [prototype/BUILD_PROMPT.md] is the full build specification: every screen, the exact wording, the engine calls, the installers, and the checks.
* [prototype/minimal-ui/canvas] holds the source of the design canvas.

The rest of this file is the README of qBittorrent itself.

[prototype/BUILD_PROMPT.md]: prototype/BUILD_PROMPT.md
[prototype/minimal-ui/canvas]: prototype/minimal-ui/canvas
[prototype/README.md]: prototype/README.md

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
