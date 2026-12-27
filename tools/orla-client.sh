#!/usr/bin/env bash
# What a development session of Orla runs: the supervisor and the shell of the build whose QML modules the session has, or
# else of build/dev. Started by KWin, through
# tools/run-orla.sh or a test. Never run it in your own desktop: the shell needs its own session, and refuses others.
set -euo pipefail

root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd -P)
[[ ${WAYLAND_DISPLAY-} == orla-dev-* ]] || { printf 'Error: only inside of a nested session.\n' >&2; exit 1; }
build=$root/build/dev
[[ ${QML_IMPORT_PATH-} != "$root/build/release/qml" ]] || build=$root/build/release
exec "$build/lib/orla/orla-session" "$build/bin/orla-shell"
