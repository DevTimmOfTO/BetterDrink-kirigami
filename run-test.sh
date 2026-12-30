#!/usr/bin/env bash
# Builds BetterDrink if needed and starts it with a separate test profile,
# so your real BetterDrink settings and history are never touched.
#
#   ./run-test.sh           sample data (created on first run, then kept, so
#                           what you log survives closing and reopening)
#   ./run-test.sh --reset   start over with fresh sample data
#   ./run-test.sh --empty   an empty profile, like a brand-new install
#   ./run-test.sh --real    your real profile (~/.config/betterdrink-kirigamirc)
#
# The test profiles live in ~/.cache/betterdrink-test/.
set -euo pipefail

cd "$(dirname "$(readlink -f "$0")")"

mode="${1:-sample}"
case "$mode" in
    sample|--reset|--empty|--real) ;;
    -h|--help) sed -n '2,11p' "$0" | sed 's/^# \{0,1\}//'; exit 0 ;;
    *) echo "Unknown option: $mode (try --help)" >&2; exit 1 ;;
esac

# Build (configures the first time).
if [ ! -f build/CMakeCache.txt ]; then
    cmake -S . -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo
fi
cmake --build build -j"$(nproc)"

binary="$PWD/build/bin/betterdrink-kirigami"
profiles="${XDG_CACHE_HOME:-$HOME/.cache}/betterdrink-test"
real_config="${XDG_CONFIG_HOME:-$HOME/.config}"

# A test profile replaces the whole config folder, so link in your KDE
# colors and fonts to keep the app looking like the rest of your desktop.
share_desktop_look() {
    if [ -f "$real_config/kdeglobals" ]; then
        ln -sf "$real_config/kdeglobals" "$1/kdeglobals"
    fi
}

case "$mode" in
    --real)
        exec "$binary"
        ;;
    --empty)
        rm -rf "$profiles/empty"
        mkdir -p "$profiles/empty"
        share_desktop_look "$profiles/empty"
        XDG_CONFIG_HOME="$profiles/empty" exec "$binary"
        ;;
    *)
        if [ "$mode" = "--reset" ] || [ ! -f "$profiles/sample/betterdrink-kirigamirc" ]; then
            mkdir -p "$profiles/sample"
            python3 tools/sample-data.py "$profiles/sample/betterdrink-kirigamirc"
        fi
        share_desktop_look "$profiles/sample"
        XDG_CONFIG_HOME="$profiles/sample" exec "$binary"
        ;;
esac
