#!/usr/bin/env bash
# Build the package of Orla from the files of the repository as they are now. Installs nothing in this computer.
#
# Usage: packages/build.sh [--clean] [FOLDER]
#
# The package goes to FOLDER, or to build/package. When something that it needs is missing, makepkg says what it is and
# stops: it is not installed from here.
#
#   --clean                 for other people: in a system of Arch Linux of its own, for any x86-64 processor. The first
#                           time downloads about 1 GB to build/clean.
#   ORLA_RELEASE=NUMBER     the release of the package, to build the same version again for another KWin.
set -euo pipefail

root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
clean=false
if [[ ${1:-} == --clean ]]; then
    clean=true
    shift
fi
folder=${1:-$root/build/package}
mkdir -p "$folder"
folder=$(cd -- "$folder" && pwd)
# A folder of its own, and never one that was there.
work=$(mktemp -d "$folder/work.XXXXXX")
trap 'rm -rf -- "$work"' EXIT
cp "$root"/packages/orla-desktop/* "$work"
cd "$work"
name=$(. ./PKGBUILD && echo "$pkgname-$pkgver")

# Also what git does not know yet, but neither the builds, nor what was taken out of the tree, nor what .gitattributes
# leaves out.
git -C "$root" ls-files --cached --others --exclude-standard -z |
    git -C "$root" check-attr --stdin -z export-ignore |
    while IFS= read -r -d '' file && IFS= read -r -d '' _ && IFS= read -r -d '' ignored; do
        [[ $ignored != set && -e $root/$file ]] && printf '%s\0' "$file"
    done |
    tar --create --zstd --directory "$root" --null --files-from=- --transform "s|^|$name/|" --owner=0 --group=0 --numeric-owner \
        --file "$name.tar.zst"

export ORLA_RELEASE=${ORLA_RELEASE:-1}
export PACKAGER=${PACKAGER:-Orla Desktop}
if $clean; then
    "$root/packages/clean_system.sh" "$work" "$folder"
else
    PKGDEST=$folder SRCDEST=$work BUILDDIR=$work makepkg --force --noconfirm --clean
fi
