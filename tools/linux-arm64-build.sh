#!/usr/bin/env bash
# Builds BetterDrink for ARM64 Linux phones running postmarketOS (or another
# Alpine-based Plasma Mobile system), inside an arm64 Alpine edge container
# that runs through qemu user emulation. The container gets the same Qt and
# KDE Frameworks packages from Alpine edge as the phone, so the binary links
# against exactly the libraries it will meet there.
#
#   tools/linux-arm64-build.sh                  build build-arm64/stage
#   tools/linux-arm64-build.sh --deploy HOST    build, then install into
#                                               ~/.local on HOST over ssh
#   tools/linux-arm64-build.sh --run HOST       as --deploy, then start it
#                                               in the phone's Plasma session
#   tools/linux-arm64-build.sh --shell          shell in the build container
#
# HOST is an ssh destination, e.g. user@172.16.42.1 (postmarketOS over USB).
# Installing into ~/.local needs no root on the phone; Plasma's session PATH
# already contains ~/.local/bin. The phone needs the runtime packages
# (kirigami, kirigami-addons, knotifications, kcolorscheme, qqc2-breeze-style),
# which Plasma Mobile installs anyway.
#
# PREFIX=/usr (or any path) in the environment changes the install prefix
# of a plain build; --deploy and --run always use ~/.local of the ssh user.
#
# Needs podman, and on a non-ARM machine qemu-user binfmt support for
# aarch64 (on an aarch64 machine the container runs natively). The first run builds
# a local image with the compilers and -dev packages (betterdrink-arm64-builder);
# delete it with `podman rmi betterdrink-arm64-builder` to pick up newer
# Alpine packages. Compiling under qemu is slow: several minutes.
set -euo pipefail

project="$(cd "$(dirname "$(readlink -f "$0")")/.." && pwd)"
work="${XDG_CACHE_HOME:-$HOME/.cache}/betterdrink-arm64"
out="$project/build-arm64"
image="betterdrink-arm64-builder"
base="docker.io/library/alpine:edge"
# postmarketOS's default user is "user"; rewritten below for --deploy.
prefix="${PREFIX:-/home/user/.local}"

mode=build host=""
case "${1:-}" in
    --deploy|--run) mode="${1#--}"; host="${2:?$1 needs an ssh destination}" ;;
    --shell) mode=shell ;;
    ""|--build) ;;
    *) sed -n '2,28p' "$0"; exit 1 ;;
esac

if [ -n "$host" ]; then
    prefix="$(ssh -o BatchMode=yes "$host" 'echo $HOME')/.local"
fi

mkdir -p "$work" "$out"

# ---- aarch64 emulation inside the container ---------------------------------
# The kernel's binfmt entry names an interpreter path. Without the F flag
# that path is opened inside the container at exec time, so a static qemu
# has to be mounted there. SELinux would stop the container from executing
# that bind-mounted file, hence label=disable.
binfmt=/proc/sys/fs/binfmt_misc/qemu-aarch64
emu_args=(--arch arm64 --security-opt label=disable)
if [ "$(uname -m)" = aarch64 ]; then
    :   # native, e.g. a GitHub arm64 runner
elif [ ! -e "$binfmt" ]; then
    echo "No aarch64 binfmt handler: install qemu-user-static (or qemu-user-binfmt)" >&2
    exit 1
elif ! grep -q '^flags:.*F' "$binfmt"; then
    interp="$(sed -n 's/^interpreter //p' "$binfmt")"
    static="$interp"
    if ! { [ -x "$static" ] && file -L "$static" | grep -q 'static'; }; then
        static="$work/qemu/usr/bin/qemu-aarch64-static"
        if [ ! -x "$static" ]; then
            command -v dnf >/dev/null || {
                echo "Need a static qemu-aarch64 at $interp (package qemu-user-static)" >&2
                exit 1
            }
            echo "Fetching a static qemu-aarch64 into $work/qemu (not installed system-wide)"
            mkdir -p "$work/qemu"
            ( cd "$work/qemu" && dnf download -q qemu-user-static-aarch64 &&
              rpm2cpio qemu-user-static-aarch64-*.rpm | cpio -idm --quiet )
        fi
    fi
    emu_args+=(-v "$static:$interp:ro")
fi

# ---- Builder image ----------------------------------------------------------
if ! podman image exists "$image"; then
    echo "Creating $image (compilers, Qt and KF6 -dev packages from Alpine edge)"
    podman rm -f betterdrink-arm64-setup >/dev/null 2>&1 || true
    podman run "${emu_args[@]}" --name betterdrink-arm64-setup "$base" sh -euc '
        apk add --no-cache build-base cmake samurai extra-cmake-modules gettext \
            qt6-qtbase-dev qt6-qtdeclarative-dev qt6-qtsvg-dev \
            kirigami-dev kirigami-addons-dev kconfig-dev kcoreaddons-dev \
            ki18n-dev knotifications-dev kcolorscheme-dev'
    podman commit -q betterdrink-arm64-setup "$image" >/dev/null
    podman rm betterdrink-arm64-setup >/dev/null
fi

run_args=(--rm "${emu_args[@]}"
     -v "$project:/project:ro" -v "$out:/out" -e PREFIX="$prefix" "$image")

if [ "$mode" = shell ]; then
    exec podman run -it "${run_args[@]}" sh
fi
run=(podman run "${run_args[@]}")

# ---- Build ------------------------------------------------------------------
# The build tree lives in /out/build so a second run only recompiles what
# changed. Sources are copied (not built in place) because /project is
# read-only and its own build folders must stay out.
"${run[@]}" sh -euc '
    mkdir -p /out/src /out/build
    cd /project
    tar --exclude="./build*" --exclude=./.git -cf - . | tar -C /out/src -xf -
    cmake -S /out/src -B /out/build -G Ninja \
        -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF \
        -DCMAKE_INSTALL_PREFIX="$PREFIX"
    cmake --build /out/build -j"$(nproc)"
    rm -rf /out/stage
    DESTDIR=/out/stage cmake --install /out/build >/dev/null
    file /out/stage"$PREFIX"/bin/betterdrink-kirigami 2>/dev/null ||
        ls -l /out/stage"$PREFIX"/bin/betterdrink-kirigami
'
echo "Built: $out/stage$prefix"

[ "$mode" = build ] && exit 0

# ---- Deploy -----------------------------------------------------------------
echo "Installing into $prefix on $host"
tar -C "$out/stage$prefix" -cf - . | ssh "$host" "mkdir -p '$prefix' && tar -C '$prefix' -xf -"
# Let the launcher see the new .desktop file and icon.
ssh "$host" 'command -v kbuildsycoca6 >/dev/null && kbuildsycoca6 >/dev/null 2>&1 || true'

[ "$mode" = deploy ] && exit 0

# ---- Run in the phone's Plasma session ---------------------------------------
# Borrow the Wayland/DBus environment of the running session from the
# systemd user manager, so the window opens on the phone's screen.
echo "Starting betterdrink-kirigami on $host (log: ~/betterdrink.log there)"
ssh "$host" 'pkill -x betterdrink-kirigami 2>/dev/null; sleep 0.5
    eval "$(systemctl --user show-environment | grep -E "^(WAYLAND_DISPLAY|XDG_RUNTIME_DIR|DBUS_SESSION_BUS_ADDRESS|XDG_CURRENT_DESKTOP|QT_QUICK_CONTROLS_STYLE|QT_QUICK_CONTROLS_MOBILE|PLASMA_PLATFORM|QT_QPA_PLATFORMTHEME|KDE_FULL_SESSION|XDG_SESSION_TYPE|PATH)=" | sed "s/^/export /")"
    setsid -f env QT_FORCE_STDERR_LOGGING=1 betterdrink-kirigami >~/betterdrink.log 2>&1 </dev/null
    sleep 4; pgrep -a betterdrink-kirigami || { echo "Not running; log:"; cat ~/betterdrink.log; exit 1; }'
