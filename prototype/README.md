# sTorrent prototype

This folder holds the design for **sTorrent**, a minimal interface for qBittorrent that this fork plans to build.
Nothing here is compiled into the application. It is a picture of the goal and the instructions to reach it.

## What is here

| Path | What it is |
| --- | --- |
| [BUILD_PROMPT.md] | One complete prompt for a coding agent. It describes the app, every screen, the exact wording, the engine calls to use, the installers, and how to check the result. |
| [minimal-ui/canvas/Main.dc.html] | The main window. It is interactive in the canvas: search, filter, sort, list and table views, multi-select, details, dialogs, settings. |
| [minimal-ui/canvas/Mini.dc.html] | The mini view: one small box with every torrent on one line. |
| [minimal-ui/canvas/Menus.dc.html] | The three right-click menus: one torrent, several torrents, one file. |
| [minimal-ui/canvas/States.dc.html] | Twelve empty and error states. |
| [minimal-ui/canvas/canvas.json] | Position and size of the four boards on the canvas. |
| [minimal-ui/canvas/kds-tokens.css] | Colour, spacing, radius and type values for the light and dark themes. |

[BUILD_PROMPT.md]: BUILD_PROMPT.md
[minimal-ui/canvas/canvas.json]: minimal-ui/canvas/canvas.json
[minimal-ui/canvas/kds-tokens.css]: minimal-ui/canvas/kds-tokens.css
[minimal-ui/canvas/Main.dc.html]: minimal-ui/canvas/Main.dc.html
[minimal-ui/canvas/Menus.dc.html]: minimal-ui/canvas/Menus.dc.html
[minimal-ui/canvas/Mini.dc.html]: minimal-ui/canvas/Mini.dc.html
[minimal-ui/canvas/States.dc.html]: minimal-ui/canvas/States.dc.html

## How to view it

The live prototype is a Claude design canvas:
<https://claude.ai/artifact/UcD9NfAKeEb855t13Eu9Kp>

The canvas is private to the owner of this fork until the owner shares it.

The `.dc.html` files are the source of that canvas. They do not run in a browser on their own.
They need the canvas runtime and the component files of Kushagra Design System 2, which are not copied into this repository.
Read them as a specification: the markup at the top of each file is the layout, and the script at the bottom is the behaviour.

All torrents, speeds and paths in the prototype are sample data.

## What the design covers

- One box that searches torrent names and file names, and also accepts a magnet link.
- Quick ways to add: paste a magnet link, open one or more `.torrent` files, or drop them on the window.
- A list view and a table view, with filters and sorting that both views share.
- Multi-select with pause, resume and remove. Deleting the downloaded files is a separate tick, off by default.
- A short details pane with four tabs: overview with a speed graph, files with a speed graph and priority per file, peers, trackers.
- Open the download folder of a torrent, or the folder of one file with that file selected.
- Add trackers to one torrent or to all torrents.
- Settings: start with Windows, keep the PC awake, download folder, connection limits, and what to do when all downloads finish.
- A mini view with only scroll, back to the full window, and close.
- Empty and error states that say what happened and what to do next.

## Decisions

| Topic | Decision |
| --- | --- |
| Name | sTorrent |
| Look | Kushagra Design System 2, solid surfaces, teal accent, light and dark themes |
| First target | Windows x64 setup EXE and portable ZIP |
| Second target | Linux x86_64 AppImage |
| Android | Not planned. qBittorrent has no Android port. |
| Left out on purpose | RSS, search plugins, categories, tags, speed limits, scheduler, Web UI settings |

## Changing the design

Change the canvas first. Then copy the changed `.dc.html` files and `canvas.json` into `minimal-ui/canvas/`, and update [BUILD_PROMPT.md] so that the prompt and the prototype say the same thing.
