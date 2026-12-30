# BetterDrink (Kirigami)

A drink tracker and hydration reminder for Plasma desktop, Plasma Mobile and
Android, built with Qt 6, KDE Frameworks 6 and Kirigami.

It is the KDE counterpart of [BetterDrink](https://github.com/DevTimmOfTO/BetterDrink),
a Flutter app. Behavior and data formats follow that app closely, but the UI
follows KDE's conventions: Breeze styling, Kirigami navigation, KConfig for
storage and KNotification for reminders. An optional branded "BetterDrink"
style is available in Settings.

> **Status: early development (0.2).** It builds and runs on the Plasma
> desktop, on a postmarketOS phone (Pixel 6) and as an Android APK. Reminders
> only arrive while the app is running (see [Limitations](#limitations)).

## Features

- **Hydration**: countdown ring to the next reminder, today's total against
  a daily goal, quick-add for water, coffee and tea (coffee and tea count at
  a reduced rate), editable history and a 14-day chart.
- **Sugar**: preset and custom sugary drinks, grams today against the WHO
  guideline, history and a 14-day trend.
- **Alcohol**: a rough blood-alcohol estimate (Widmark formula) with a
  countdown to zero, personalized by sex, age and weight, plus a 14-day
  trend and links to help resources.
- **Streaks**: your logging streak, achievements, and friends' streaks
  shared as short text codes you paste into any chat. There's no server
  and no account.
- **Reminders**: interval, active hours and a custom message, with a
  "Drank it" action on the notification. Optionally hold reminders back
  while the screen is locked.
- **Appearance**: follows the system's KDE color scheme, or uses the
  BetterDrink style in light or dark.
- Everything is stored locally with KConfig.

## Building

### Linux desktop

You need CMake, Extra CMake Modules, Qt 6 (Core, Gui, Qml, Quick,
QuickControls2, Widgets, optionally DBus), KDE Frameworks 6.8 or newer
(CoreAddons, Config, I18n, Kirigami, ColorScheme), plus kirigami-addons and
KNotifications at runtime.

On Fedora:

```sh
sudo dnf install cmake ninja-build gcc-c++ extra-cmake-modules \
  qt6-qtbase-devel qt6-qtdeclarative-devel qt6-qtsvg-devel \
  kf6-kirigami-devel kf6-kirigami-addons kf6-kcoreaddons-devel \
  kf6-kconfig-devel kf6-ki18n-devel kf6-kcolorscheme-devel kf6-knotifications
```

Then build, test and run:

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build
./build/bin/betterdrink-kirigami
```

Reminders only show if the app is installed, so that KNotification finds
its `.notifyrc` file:

```sh
cmake -S . -B build -DCMAKE_INSTALL_PREFIX=$HOME/.local
cmake --build build && cmake --install build
```

`./run-test.sh` runs the app against a separate test profile filled with
sample data (`--empty` for a fresh profile, `--real` for your own data,
`--help` for more).

### postmarketOS and other Alpine-based Plasma Mobile phones

```sh
tools/linux-arm64-build.sh                       # → build-arm64/stage
tools/linux-arm64-build.sh --run user@172.16.42.1 # build, install, start
```

The script compiles in an arm64 Alpine edge container, so the binary links
against the same Qt and KDE packages the phone has. On an x86 PC that
container runs through qemu, which takes several minutes the first time.
`--deploy`/`--run` copy the app into `~/.local` on the phone over SSH,
which needs no root. `172.16.42.1` is the phone's address on
postmarketOS's USB network.

On other phone distributions (Manjaro ARM, Debian-based ones), build on the
phone itself with the desktop instructions above.

### Android

```sh
tools/android-build.sh                     # → build-android/betterdrink-arm64.apk
adb install -r build-android/betterdrink-arm64.apk
```

Needs podman (or docker) and about 10 GB of disk. The build runs inside
KDE's own Android CI image and downloads prebuilt KDE Frameworks for Android
from KDE's package registry, using the dependency list in `.kde-ci.yml`.
Work files live in `~/.cache/betterdrink-android/`. Use
`tools/android-build.sh --shell` to open a shell in the container.

The APK is arm64 only and needs Android 9 or newer.

**Signing.** Android installs a new APK over an old one only if both are
signed with the same key. To sign with your own fixed key, set:

```sh
export BETTERDRINK_KEYSTORE=/path/to/android-release.keystore
export BETTERDRINK_KEYSTORE_PASSWORD=...
export BETTERDRINK_KEY_ALIAS=betterdrink   # the default
tools/android-build.sh
```

You can create a key with:

```sh
keytool -genkeypair -keystore android-release.keystore -storetype PKCS12 \
  -alias betterdrink -keyalg RSA -keysize 4096 -validity 10000
```

Keep it out of the repository, and back it up: without the key, existing
installs can't be updated. Without these variables, the script makes a
local debug key once and reuses it.

### Continuous integration

[`.github/workflows/build.yml`](.github/workflows/build.yml) builds and
tests the desktop version on every push and pull request. On pushes to
`main` it also builds the Android APK and the postmarketOS tarball, which
you can download from the run's artifacts. Pushing a tag such as `v0.2.0`
publishes both as a GitHub release. The postmarketOS build uses GitHub's
free arm64 runners, which are only available to public repositories, so it
is skipped while the repository is private.

CI signs the APK with the same fixed key every time, taken from two
repository secrets (Settings → Secrets and variables → Actions):

| Secret | Value |
| --- | --- |
| `ANDROID_KEYSTORE_BASE64` | the keystore file, base64-encoded: `base64 -w0 android-release.keystore` |
| `ANDROID_KEYSTORE_PASSWORD` | its password |

With the GitHub CLI:

```sh
base64 -w0 android-release.keystore | gh secret set ANDROID_KEYSTORE_BASE64
gh secret set ANDROID_KEYSTORE_PASSWORD
```

If the secrets are missing, branch builds fall back to a throwaway debug
key with a warning, and tagged releases fail. That way, a release is never
signed with the wrong key.

## Project layout

```
main.cpp            app setup, KAboutData, screenshot mode for development
src/core/           pure logic (scheduling, streaks, calculators, history),
                    no Qt Quick, unit tested in tests/
src/*backend.*      QML singletons per page (Hydration, Sugar, Alcohol,
                    Leaderboard, Appearance) with KConfig persistence
qml/Main.qml        window, navigation, notifications
qml/screens/        one file per page
qml/widgets/        shared components (rings, charts, dialogs, cards)
icons/              the app's own symbolic drink and achievement icons
data/               desktop file, notifyrc, AppStream metadata, app icon,
                    BetterDrink color schemes
android/            Android manifest and launcher icons
tools/              Android and arm64 build scripts, sample-data generator
```

## Limitations

- **Reminders only fire while the app is running.** KNotification can't
  schedule a notification for later, so the app uses an in-process timer.
  On Android, a closed app gets no reminders. On a phone, a suspended
  system delays them until it wakes up. Fixing this on Android needs an
  `AlarmManager` bridge.
- **The "Drank it" action needs the app running**, for the same reason.
- **Android asks for exact-alarm permission at every start.** It opens the
  system settings page, since there's no runtime dialog for that
  permission.
- **No translations yet.** Strings use KI18n, and a `po/` folder would be
  installed automatically.

## License

BetterDrink is licensed under the [GNU General Public License v3.0](LICENSE).
