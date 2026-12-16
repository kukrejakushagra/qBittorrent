# sTorrent installer for Windows

`storrent.nsi` builds the setup program of sTorrent with [NSIS] 3. It needs no extra NSIS plugins.

1. Put `storrent.exe` (and any files it needs beside it) in a folder.

2. Run:

   ```shell
   makensis -DSTORRENT_VERSION=1.0.0 -DSTORRENT_DIST_DIR=<that folder> storrent.nsi
   ```

The result is `storrent_<version>_x64_setup.exe` in this folder.

The setup program installs to `%ProgramFiles%\sTorrent` and uses its own registry keys, so it does not touch
an installed qBittorrent. It offers a Start menu shortcut, a desktop shortcut, and to open `.torrent` files and
magnet links with sTorrent. The uninstaller asks whether to keep the settings. It never removes downloaded files.

The setup program says that sTorrent is a fork of qBittorrent, links to the source code, and shows the
Graphite + blue sTorrent logo:

| File | What it is |
| --- | --- |
| `storrent-installer.svg` | The logo the pictures are made from |
| `storrent-installer.ico` | Icon of the setup program and the uninstaller (16 to 256 pixels) |
| `welcome.bmp` | Picture on the left of the first and last page (164 x 314 pixels, 24-bit) |
| `header.bmp` | Picture at the top right of the other pages (150 x 57 pixels, 24-bit) |

For a portable copy, put `storrent.exe` in a folder and create an empty folder named `profile` beside it.
sTorrent then keeps all its settings in that folder.

[NSIS]: https://nsis.sourceforge.io
