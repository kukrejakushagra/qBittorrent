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

For a portable copy, put `storrent.exe` in a folder and create an empty folder named `profile` beside it.
sTorrent then keeps all its settings in that folder.

[NSIS]: https://nsis.sourceforge.io
