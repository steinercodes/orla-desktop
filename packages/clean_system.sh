#!/usr/bin/env bash
# Runs makepkg in a system of Arch Linux made only for that, in build/clean: with the official repositories, their options
# for any x86-64 processor, and nothing else than what the package asks for. Without the administrator, and without
# changing anything outside that folder. packages/build.sh --clean calls this.
#
# Usage: packages/clean_system.sh WORK FOLDER
set -euo pipefail

here=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
work=$1
folder=$2
place=${ORLA_CLEAN:-$here/../build/clean}
mkdir -p "$place"
place=$(cd -- "$place" && pwd)
for tool in pacstrap arch-chroot unshare; do
    command -v "$tool" > /dev/null || { echo "Missing: $tool (arch-install-scripts, util-linux)" >&2; exit 1; }
done
inside=(unshare --map-auto --map-root-user)

exec 9> "$place/lock"
flock 9
cd "$place"
mapfile -t packages < <(. "$here/orla-desktop/PKGBUILD" && printf '%s\n' base-devel namcap "${depends[@]}" "${makedepends[@]}")

if [[ ! -e ready ]]; then
    [[ ! -e system ]] || "${inside[@]}" rm -rf system
    mkdir -p system cache
    # The keys are a copy of the public ones that this computer trusts already.
    mkdir -p -m 700 keys
    cp /etc/pacman.d/gnupg/{pubring.kbx,trustdb.gpg,gpg.conf} keys/
    : > keys/pubring.gpg
    cat > pacman.conf <<END
[options]
CacheDir = $place/cache
GPGDir = $place/keys
Architecture = x86_64
ParallelDownloads = 5
SigLevel = Required DatabaseOptional
[core]
Include = /etc/pacman.d/mirrorlist
[extra]
Include = /etc/pacman.d/mirrorlist
END
    echo "Making a clean system in $place/system"
    nice ionice -c 3 pacstrap -N -c -G -M -C pacman.conf system base > strap.log 2>&1 || { tail -20 strap.log >&2; exit 1; }
    arch-chroot -N system useradd --create-home builder
    touch ready
fi

# Always as new as the repositories: Orla has to fit the KWin that people have. The programs of the clean system stay
# out of this one, and "--root" keeps the configuration of its own options.
echo "Updating the clean system"
nice ionice -c 3 pacstrap -N -c -G -M -C pacman.conf system "${packages[@]}" > update.log 2>&1 || { tail -20 update.log >&2; exit 1; }

"${inside[@]}" rm -rf system/home/builder/work
"${inside[@]}" cp -r "$work" system/home/builder/work
arch-chroot -N system chown -R builder: /home/builder/work
nice arch-chroot -N system su builder -c "cd ~/work && ORLA_RELEASE='$ORLA_RELEASE' PACKAGER='$PACKAGER' \
    SOURCE_DATE_EPOCH='${SOURCE_DATE_EPOCH:-}' makepkg --force --noconfirm --clean"
echo "What namcap says:"
arch-chroot -N system su builder -c 'cd ~/work && namcap PKGBUILD *.pkg.tar.zst' | tee "$folder/namcap.txt"
# Only the builder may look into its folder.
"${inside[@]}" sh -c 'cd system/home/builder/work && tar -cf - *.pkg.tar.zst' | tar -xf - -C "$folder" --no-same-owner
