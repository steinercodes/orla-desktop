#!/usr/bin/env bash
# Makes the disk of the virtual machine in build/vm, from the repositories that this computer already uses. Without the
# administrator, and without changing anything outside that folder. It downloads about 1 GB and needs 12 GB of room.
#
# Usage: tests/vm/make_disk.sh
#   ORLA_VM=FOLDER to have it elsewhere.
set -euo pipefail

here=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
root=$(cd -- "$here/../.." && pwd)
place=${ORLA_VM:-$root/build/vm}
if [[ -e $place/system.raw ]]; then
    echo "The disk is there already. To make another one, take this folder away first: $place" >&2
    exit 1
fi
for tool in pacstrap arch-chroot unshare mkfs.ext4 ssh-keygen bsdtar qemu-system-x86_64; do
    command -v "$tool" > /dev/null || { echo "Missing: $tool (arch-install-scripts, e2fsprogs, openssh, libarchive, qemu-system-x86)" >&2; exit 1; }
done
inside=(unshare --map-auto --map-root-user)

mkdir -p "$place"/{cache,db/sync,db/local,modules,root}
cd "$place"

# The keys, the lists and the mirrors are copies, and the packages that this computer already has are only read.
mkdir -p -m 700 keys
cp /etc/pacman.d/gnupg/{pubring.kbx,trustdb.gpg,gpg.conf} keys/
: > keys/pubring.gpg
cp /var/lib/pacman/sync/*.db db/sync/
sed -e "s|^\[options\]\$|[options]\nCacheDir = $place/cache\nCacheDir = /var/cache/pacman/pkg\nGPGDir = $place/keys|" \
    -e '/^DownloadUser/d' /etc/pacman.conf > pacman.conf

# The parts of QEMU for an accelerated card, when this computer has only the program itself.
parts=(qemu-img virglrenderer vte3 qemu-ui-{opengl,egl-headless,gtk} qemu-hw-display-virtio-{gpu,gpu-gl,gpu-pci,gpu-pci-gl,vga,vga-gl})
"${inside[@]}" pacman --config pacman.conf --dbpath "$place/db" --noconfirm -Sddw "${parts[@]}"
for part in "${parts[@]}"; do
    version=$(pacman --config pacman.conf --dbpath "$place/db" -Sddp --print-format '%f' "$part")
    file=cache/$version
    [[ -e $file ]] || file=/var/cache/pacman/pkg/$version
    bsdtar -xf "$file" -C modules usr
done

mapfile -t packages < <(tr ' ' '\n' < "$here/packages.txt" | sed '/^$/d')
nice ionice -c 3 pacstrap -N -c -G -M -C pacman.conf root "${packages[@]}" > strap.log 2>&1 || { tail -20 strap.log >&2; exit 1; }

[[ -e key ]] || ssh-keygen -q -t ed25519 -N '' -C orla-vm -f key
"${inside[@]}" install -D -t root/tests key.pub "$here/configure.sh"
"${inside[@]}" install -D -m 644 -t root/tests/mirrorlists /etc/pacman.d/*mirrorlist
arch-chroot -N root bash /tests/configure.sh > configure.log 2>&1 || { tail -20 configure.log >&2; exit 1; }
"${inside[@]}" rm -r "$place/root/tests"
"${inside[@]}" cat root/boot/vmlinuz > vmlinuz
"${inside[@]}" cat root/boot/initramfs.img > initramfs.img

truncate -s 16G system.new
nice ionice -c 3 "${inside[@]}" mkfs.ext4 -q -F -L orla-vm -d root system.new
mv system.new system.raw
# The disk has all of it now.
"${inside[@]}" rm -r "$place/root" "$place/cache"
echo "Ready: $place/system.raw"
