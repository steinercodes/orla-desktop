#!/usr/bin/env bash
# Open Orla in a window of your current desktop, without replacing anything.
set -euo pipefail

usage() {
    cat <<'HELP'
Usage: bash tools/run-orla.sh [--width N] [--height N] [--outputs N] [--reset] [--host-services] [--debug]
Opens a nested session of Orla with the programs of build/release, as fast as an installed one. With --debug, those of
build/dev, which are slower and check themselves. Its preferences, home directory and the data of
the applications that you open there stay in .orla-dev/profile.orla, apart from yours. --reset starts with a new
profile, and keeps only the one before, in .orla-dev/profile.orla.old. The applications are the ones of this computer and
are not confined: they reach the network and, if you look for them, your files.
Its sound server, its networks and its devices are simulated, so nothing there is heard or changes this computer.
--host-services uses the real ones instead: the volume, the network and the devices that you choose in Orla are then the
ones of this computer. Leaving the network there takes this computer off the network.
Leave with the Orla menu, or close the window.
HELP
}

root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd -P)
options=()
reset=false
services=simulated
preset=release
profile=$root/.orla-dev/profile.orla
while (($#)); do
    case "$1" in
        --width|--height|--outputs)
            (($# >= 2)) || { printf 'Error: missing value of %s\n' "$1" >&2; exit 1; }
            options+=("$1" "$2")
            shift 2 ;;
        --reset) reset=true; shift ;;
        --host-services) services=host; shift ;;
        --debug) preset=dev; shift ;;
        --help|-h) usage; exit 0 ;;
        *) printf 'Error: unsupported argument: %s\n' "$1" >&2; exit 1 ;;
    esac
done
build=$root/build/$preset
for program in lib/orla/orla-session bin/orla-shell; do
    [[ -x $build/$program ]] ||
        { printf 'Error: build it first: cmake --preset %s && cmake --build --preset %s\n' "$preset" "$preset" >&2; exit 1; }
done
if $reset && [[ -d $profile ]]; then
    # The lock tells whether a session is using it.
    exec {lock}< "$profile"
    flock --nonblock "$lock" || { printf 'Error: a session is using this profile.\n' >&2; exit 1; }
    rm -rf -- "$profile.old"
    mv -- "$profile" "$profile.old"
    exec {lock}<&-
fi
exec bash "$root/tools/run-nested.sh" --profile orla --defaults "$root/resources/session" --private-home --xwayland \
    --data-path "$build/share" --plugin-path "$build/plugins" --qml-path "$build/qml" \
    --global-shortcuts --services "$services" \
    --client "$root/tools/orla-client.sh" "${options[@]}"
