# sTorrent for Android: research findings

Three research parts answered `RESEARCH_PROMPT.md` in December 2026. This is the short version.
The build specification that follows from it is `ANDROID_BUILD_PROMPT.md`.

## Answers

- **Is Flud open source?** No. Flud (`com.delphicoder.flud`) is closed source, with ads and
  a paid Premium. Its engine is very likely libtorrent, but the developer does not say so. sTorrent uses Flud only
  as a model for the flow, from its public help pages: nothing is copied from it.
- **What to take from Flud:** a short first start (one download folder, notifications), magnet links that open
  from the browser, an add screen with file checkboxes and the free space, long press to select several torrents,
  one foreground service with an honest progress notification, "Wi-Fi only" with a clear reason when paused,
  and list and details side by side on tablets.
- **What to leave out:** ads, Premium, RSS, scheduling, watched folders, the piece map, six detail tabs,
  colour and font choices, and the many network settings. sTorrent keeps its own look, words and four tabs.
  It adds what Flud does not have: sharing your own files and folders.
- **Best open-source reference:** LibreTorrent (GPL-3.0, Java, libtorrent4j 2.1, release 4.1.1 in July 2026).

## Technical choice

| Option | Result |
| --- | --- |
| Kotlin, Jetpack Compose and libtorrent4j | **Chosen.** A native phone UI, a small Android layer, and an engine that LibreTorrent proves on millions of phones |
| Qt 6 for Android reusing `src/base` | Rejected. The Widgets UI does not fit a phone, so the screens would be rewritten in QML anyway, and the NDK build of the whole stack is heavy |
| qBittorrent-nox in Termux | Rejected. Not usable by normal people |

- libtorrent4j 2.1.0-39 (February 2026, MIT) has native libraries for all four Android CPU types,
  16 KB page aligned, and covers every sTorrent feature, including making torrents and seed mode.
- Background work needs a foreground service of type `specialUse`: `dataSync` stops after 6 hours a day
  from Android 15, which does not work for seeding.
- libtorrent needs real file paths. Downloads go to `Download/sTorrent`. Other folders and sharing a picked
  file without copying it need the optional "All files access", which is fine for GitHub and F-Droid
  but restricted on Google Play.

## Build and test in this environment

- A release APK builds in a plain Linux container with the command-line Android SDK and Gradle.
  The known-good versions are in `ANDROID_BUILD_PROMPT.md` section 1.
- There is no hardware support for an emulator here, so the UI is checked with Robolectric and Roborazzi
  screenshots on the JVM. Real devices are for the owner.
- GitHub Actions builds the APK on every push to `android/`, and a `storrent-v*` tag attaches it to the release.

## Risks

1. libtorrent4j has one maintainer and no release since February 2026. It lacks the fixes in libtorrent 2.1.1 to 2.1.3.
   If it stops, the fallback is to build it from its public scripts.
2. Scoped storage: writing to `Download/sTorrent` without a permission must be checked on real phones
   (Android 11 to 17).
3. Android background limits and phone makers' battery savers can stop long seeding with the screen off.
4. Android developer verification becomes global in 2027. The package name should be registered before then.

## Questions for the owner (defaults used until answered)

| Question | Default used |
| --- | --- |
| GitHub only, or also F-Droid or Google Play? | GitHub releases only |
| Is "All files access" acceptable? | Yes, as an option. Without it, sharing copies the item first |
| Keep seeding after a download finishes? | Yes, as on the desktop. Settings can change it to "Stop sTorrent" |
| Minimum Android version | Android 9 (API 28), required by libtorrent4j |
| Application ID | `io.github.kukrejakushagra.storrent` |
| Release signing key | The owner makes it and stores it as GitHub secrets. Without it, CI signs with a debug key |
| Licence of the Android code | GPL-2.0-or-later, as the rest of the repository |
| Power features (only while charging, VPN only, RSS, schedule) | Not in the first version |
| Home screen widget | Not in the first version; the notification replaces the mini view |
