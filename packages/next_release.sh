#!/usr/bin/env bash
# Says the number of the release to build now, or nothing when the package that people have still fits the packages of
# Arch Linux. It installs that package to know, so it only runs in a system that is thrown away.
#
# Usage: CI=true packages/next_release.sh FOLDER          FOLDER has the packages that are published
set -euo pipefail

if [[ ${CI:-} != true || $EUID != 0 ]]; then
    echo "Only for the administrator of a system that is thrown away." >&2
    exit 1
fi
here=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
version=$(. "$here/orla-desktop/PKGBUILD" && echo "$pkgver")
last=$(find "$1" -name "orla-desktop-$version-*-x86_64.pkg.tar.zst" | sort -V | tail -n 1)
if [[ -z $last ]]; then
    echo 1
    exit
fi
# Without its signature beside it, because this system does not know the key. It only looks at the package.
alone=$(mktemp -d)
cp "$last" "$alone"
pacman -U --noconfirm "$alone"/*.pkg.tar.zst >&2
if [[ -n $(/usr/lib/orla/orla-fit | tee /dev/stderr) ]]; then
    number=${last%-x86_64.pkg.tar.zst}
    echo $((${number##*-} + 1))
fi
