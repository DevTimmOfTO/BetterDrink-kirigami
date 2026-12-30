#!/usr/bin/env bash
# Builds an Android APK of BetterDrink inside KDE's own Android CI container
# (Qt for Android, the NDK and SDK preinstalled), with KDE Frameworks
# downloaded prebuilt from KDE's CI package registry, the way KDE's GitLab CI
# builds apps for Android. Nothing is compiled from source except this app.
#
#   tools/android-build.sh            build build-android/betterdrink-arm64.apk
#   tools/android-build.sh --shell    open a shell in the build container
#
# Needs podman (or docker). The project folder is mounted read-only; the
# work folder (dependency downloads, build tree) is ~/.cache/betterdrink-android.
# The APK is signed with a debug key (~/.cache/betterdrink-android/
# debug.keystore): fine for installing with adb, not for a store.
set -euo pipefail

project="$(cd "$(dirname "$(readlink -f "$0")")/.." && pwd)"
work="${XDG_CACHE_HOME:-$HOME/.cache}/betterdrink-android"
image="invent-registry.kde.org/sysadmin/ci-images/android-qt611-ci:latest"
# KDE CI's package registry for this Qt version; keep in step with the image.
package_project="teams/ci-artifacts/android-qt6.11"

engine="$(command -v podman || command -v docker || true)"
if [ -z "$engine" ]; then
    echo "podman or docker is needed" >&2
    exit 1
fi

mkdir -p "$work/cache" "$project/build-android"

# KDE's CI scripts and the project metadata they resolve dependencies with.
for repo in ci-utilities repo-metadata; do
    if [ -d "$work/$repo/.git" ]; then
        git -C "$work/$repo" pull -q --ff-only || echo "Could not update $repo, using the copy from before"
    else
        git clone -q --depth 1 "https://invent.kde.org/sysadmin/$repo.git" "$work/$repo"
    fi
done
ln -sfn ../repo-metadata "$work/ci-utilities/repo-metadata"

inner=$(cat <<'EOF'
set -euo pipefail
# A copy of the sources, so the build never writes into the project folder.
# _install (the downloaded dependencies) is kept between runs.
mkdir -p /work/src
find /work/src -mindepth 1 -maxdepth 1 ! -name _install -exec rm -rf {} +
tar -C /project --exclude='./build*' --exclude=./.git -cf - . | tar -C /work/src -xf -
cd /work/src

if [ "${1:-}" = "--shell" ]; then
    exec bash
fi

echo "== Downloading prebuilt KDE Frameworks for Android"
KDECI_CACHE_PATH=/work/cache \
KDECI_GITLAB_SERVER=https://invent.kde.org/ \
KDECI_PACKAGE_PROJECT="$PACKAGE_PROJECT" \
    python3 -u /work/ci-utilities/run-ci-build.py \
        --project betterdrink-kirigami --branch master \
        --platform Android/Qt6/Shared --only-setup-environment > /work/setup.log

qt=/home/user/android-arm64-clang
echo "== Configuring"
cmake -S . -B /work/build -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DBUILD_TESTING=OFF \
    -DCMAKE_TOOLCHAIN_FILE="$qt/lib/cmake/Qt6/qt.toolchain.cmake" \
    -DQT_CHAINLOAD_TOOLCHAIN_FILE=/work/src/_install/share/ECM/toolchain/Android.cmake \
    -DKF6_HOST_TOOLING=/opt/nativetooling6/lib/x86_64-linux-gnu/cmake/ \
    -DECM_ADDITIONAL_FIND_ROOT_PATH="/work/src/_install;$qt" \
    -DCMAKE_PREFIX_PATH="/work/src/_install" \
    -DCMAKE_INSTALL_PREFIX="/work/src/_install" \
    -DCMAKE_ANDROID_API=28 \
    -DQT_ANDROID_SIGN_APK=OFF

echo "== Building"
cmake --build /work/build -j"$(nproc)"
# Installs into the dependencies' prefix: Kirigami's icon macro installs the
# Breeze icons next to Kirigami's own QML module, which androiddeployqt then
# bundles together with it.
cmake --install /work/build > /dev/null
icons=/work/build/android-package/assets/qml/org/kde/kirigami/breeze-internal
rm -rf "$icons"
mkdir -p "$(dirname "$icons")"
cp -r /work/src/_install/lib/qml/org/kde/kirigami/breeze-internal "$icons"
# androiddeployqt copies the package folder only into a fresh android-build
# folder, so changes there (like the icons above) need a clean one.
rm -rf /work/build/android-build
cmake --build /work/build --target apk

# Sign with a debug key (made once, kept in the work folder), so adb and
# the emulator accept the APK.
keystore=/work/debug.keystore
if [ ! -f "$keystore" ]; then
    keytool -genkeypair -keystore "$keystore" -storepass android -keypass android \
        -alias androiddebugkey -keyalg RSA -keysize 2048 -validity 10000 \
        -dname "CN=Android Debug,O=Android,C=US" > /dev/null 2>&1
fi
tools="$ANDROID_HOME/build-tools/$ANDROID_BUILD_TOOLS_REVISION"
unsigned=$(find /work/build/android-build -name '*-unsigned.apk' -path '*outputs/apk*' | head -1)
"$tools/zipalign" -f -p 4 "$unsigned" /work/aligned.apk
"$tools/apksigner" sign --ks "$keystore" --ks-pass pass:android --out /out/betterdrink-arm64.apk /work/aligned.apk
echo "== Done: build-android/betterdrink-arm64.apk"
EOF
)

tty_flags=()
[ -t 0 ] && tty_flags=(-it)

exec "$engine" run --rm "${tty_flags[@]}" \
    --userns=keep-id \
    -e PACKAGE_PROJECT="$package_project" \
    -v "$project:/project:ro,Z" \
    -v "$work:/work:Z" \
    -v "$project/build-android:/out:Z" \
    "$image" bash -c "$inner" bash "$@"
