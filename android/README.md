# sTorrent for Android

sTorrent for Android is a minimal BitTorrent app for phones and tablets. It downloads torrents and magnet links,
and it shares your own files and folders: it makes a torrent, starts seeding it and gives you a magnet link to send.
It uses the same words, colours and themes (System, Light, Dark and Sepia) as sTorrent on the desktop.

The app is written in Kotlin with Jetpack Compose. The engine is [libtorrent](https://www.libtorrent.org/)
through [libtorrent4j](https://github.com/aldenml/libtorrent4j). The specification is in
[`prototype/android/ANDROID_BUILD_PROMPT.md`](../prototype/android/ANDROID_BUILD_PROMPT.md).

## Requirements

- To use the app: Android 9 (API 28) or later, on an arm64-v8a, armeabi-v7a or x86_64 device.
- To build it: JDK 21 and the Android SDK with the Android 17 platform (API 37.2) and its build tools.
  Android Studio is not needed. Gradle comes with the wrapper (`./gradlew`).
  Tell Gradle where the SDK is with `ANDROID_HOME`, or with `sdk.dir` in `android/local.properties`.

## Build

Run every command in the `android` folder.

```sh
./gradlew assembleDebug
./gradlew assembleRelease
```

The APKs are in `app/build/outputs/apk/debug/` and `app/build/outputs/apk/release/`.
There is one APK per CPU type (`app-arm64-v8a-release.apk`, `app-armeabi-v7a-release.apk`,
`app-x86_64-release.apk`) and one universal APK (`app-universal-release.apk`) that runs on all of them.
The version is the desktop version from `src/gui/minimal/storrentversion.h`.

Without a release key (see [Signing](#signing)), the release APK is signed with the debug key of your computer.
Such an APK installs and runs, but it is not an official build, and a phone cannot update it with an APK that has another signature.

## Tests and screenshots

```sh
./gradlew testDebugUnitTest
./gradlew recordRoborazziDebug
./gradlew verifyRoborazziDebug
```

- `testDebugUnitTest` runs the unit tests and the screen tests on the computer, with
  [Robolectric](https://robolectric.org/) and a fake engine (`engine/FakeEngine.kt`). No phone or emulator is needed.
- `recordRoborazziDebug` writes the reference screenshots of the screens in Light, Dark and Sepia to
  `app/src/test/screenshots/`. Run it after a change to a screen, look at the new images, and commit them.
- `verifyRoborazziDebug` compares the screens with the reference screenshots and fails when one changed.
  The differences are in `app/build/outputs/roborazzi/`.

The screenshots depend on the Robolectric and Roborazzi versions and on the operating system.
Record them on Linux, as the GitHub workflow verifies them on Linux.

## Continuous integration

The workflow [`storrent_android.yaml`](../.github/workflows/storrent_android.yaml) runs on every push that changes
`android/**`. It runs the tests, verifies the screenshots, builds the debug and release APKs and uploads the release APKs
as the artifact `sTorrent-android`. Their names are `sTorrent-<version>-android-arm64-v8a.apk`,
`sTorrent-<version>-android-armeabi-v7a.apk`, `sTorrent-<version>-android-x86_64.apk` and
`sTorrent-<version>-android-universal.apk`.

A tag such as `storrent-v1.0.0` starts [`storrent_release.yaml`](../.github/workflows/storrent_release.yaml),
which calls the Android workflow and attaches the APKs to the GitHub release, beside the Windows and Linux packages.

## Install on a phone

1. Open the release on the GitHub releases page of this repository on the phone.
2. Download `sTorrent-<version>-android-arm64-v8a.apk`. Almost every phone from the last ten years is arm64-v8a.
   If you are not sure, take `sTorrent-<version>-android-universal.apk`: it is larger, but it runs on every phone.
3. Open the downloaded file. Android asks you to allow "Install unknown apps" for the browser or the Files app
   the first time. Allow it, go back and tap "Install".
4. To update, install the APK of the new release the same way. Your torrents and settings stay.

## Signing

Android installs an update only when it has the same signature as the installed app, so every release must be
signed with the same key. The owner of the repository makes the key once, on their own computer:

```sh
keytool -genkeypair -v -keystore storrent-release.jks -alias storrent \
  -keyalg RSA -keysize 4096 -validity 10000
```

Keep the file and its passwords in two safe places that are not in this repository. If the key is lost, people must
uninstall sTorrent (and lose its data) before they can install a version signed with a new key.
Never commit a key: `*.jks` and `*.keystore` are in `android/.gitignore`.

Then store the key in four repository secrets (Settings, Secrets and variables, Actions), for example with the GitHub CLI:

```sh
base64 -w 0 storrent-release.jks | gh secret set STORRENT_ANDROID_KEYSTORE_BASE64
gh secret set STORRENT_ANDROID_KEYSTORE_PASSWORD
gh secret set STORRENT_ANDROID_KEY_ALIAS --body storrent
gh secret set STORRENT_ANDROID_KEY_PASSWORD
```

The workflow writes the key to a temporary file and gives Gradle these environment variables:

| Variable | Value |
| --- | --- |
| `STORRENT_KEYSTORE` | The path of the key file |
| `STORRENT_KEYSTORE_PASSWORD` | The password of the key file |
| `STORRENT_KEY_ALIAS` | The name of the key in the file, for example `storrent` |
| `STORRENT_KEY_PASSWORD` | The password of the key |

To sign a release build on your own computer, set the same four variables before `./gradlew assembleRelease`.
Without the secrets (for example in a fork or in a pull request from a fork), the workflow still builds the release
APKs, but they are signed with the debug key of the GitHub runner and the workflow shows a warning.

## Permissions and why

| Permission | Why |
| --- | --- |
| Internet, network state | To download and upload, and to pause on mobile data when "Wi-Fi only" is on |
| Notifications (Android 13 and later) | To show the download progress and "Download finished". Asked on the first start; "no" is fine |
| Foreground service (special use, and data sync on Android 13 and lower) | To keep downloading and seeding when the app is in the background |
| Wake lock | To keep the processor awake while something transfers |
| Storage (Android 9 and 10 only) | To save downloads in the Download folder. Asked on the first start |
| All files access (optional) | To save in any folder and to share files where they are. Without it, sTorrent saves in `Download/sTorrent` and copies an item into its folder before it shares it. Settings has an "Allow" button |

"All files access" is fine for apps from GitHub and F-Droid, but Google Play allows it only for a few kinds of apps.
sTorrent is not on Google Play.

## Known limits

- The tests run on the computer with Robolectric. No emulator or instrumented test runs in this repository yet,
  and the libtorrent engine itself (native code) does not run in the screen tests.
- These need checks on real phones, with Android 9 to 17: saving in `Download/sTorrent` without "All files access",
  the copy before sharing, magnet links and .torrent files opened from other apps, the notification, and seeding with
  the screen off. Some phone makers stop background apps to save battery: "Run with the screen off" in Settings opens
  the battery settings, where you can allow sTorrent to run.
- libtorrent4j has one maintainer. If it stops, it can be built from its public scripts.

## Licence

sTorrent for Android is licensed under the GNU General Public License, version 2 or later, like the rest of this
repository. The app shows its licence and the licences of libtorrent (BSD 3-Clause), libtorrent4j (MIT),
Boost (Boost Software License 1.0), OpenSSL (Apache License 2.0) and the Geist font (SIL Open Font License 1.1)
in "About sTorrent".
