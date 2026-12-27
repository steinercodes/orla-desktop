#!/usr/bin/env bash
# Runs inside the new system, before its first start: a computer in Portuguese with GNOME, two people, and the login that
# most have. The passwords are invented, and only this machine knows them. The key of the test opens the administrator.
set -euo pipefail

ln -sf /usr/share/zoneinfo/America/Sao_Paulo /etc/localtime
sed -i 's/^#\(\(pt_BR\|en_US\)\.UTF-8 UTF-8\)/\1/' /etc/locale.gen
locale-gen
echo LANG=pt_BR.UTF-8 > /etc/locale.conf
printf 'KEYMAP=br-abnt2\nXKBLAYOUT=br\nXKBMODEL=pc105\n' > /etc/vconsole.conf
mkdir -p /etc/X11/xorg.conf.d
cat > /etc/X11/xorg.conf.d/00-keyboard.conf <<'END'
Section "InputClass"
    Identifier "keyboard"
    MatchIsKeyboard "on"
    Option "XkbLayout" "br"
    Option "XkbModel" "pc105"
EndSection
END
echo orla-vm > /etc/hostname
printf '127.0.0.1 localhost orla-vm\n::1 localhost\n' > /etc/hosts
echo '/dev/vda / ext4 rw,relatime 0 1' > /etc/fstab

# To install as a person would, with the signatures.
cp /tests/mirrorlists/* /etc/pacman.d/
pacman-key --init
pacman-key --populate

useradd --create-home --comment 'Pessoa de Teste' --groups wheel pessoa
useradd --create-home --comment 'Visita' visita
echo 'pessoa:maré-de-teste-1' | chpasswd
echo 'visita:maré-de-teste-2' | chpasswd
echo '%wheel ALL=(ALL:ALL) ALL' > /etc/sudoers.d/wheel
chmod 440 /etc/sudoers.d/wheel

mkdir -p -m 700 /root/.ssh
cp /tests/key.pub /root/.ssh/authorized_keys
chmod 600 /root/.ssh/authorized_keys
printf 'PermitRootLogin prohibit-password\nPasswordAuthentication no\n' > /etc/ssh/sshd_config.d/10-tests.conf

# Without a network that answers at once, nothing waits for it.
systemctl enable gdm NetworkManager bluetooth sshd qemu-guest-agent power-profiles-daemon serial-getty@ttyS0
systemctl disable NetworkManager-wait-online || true
# Kept over a restart, and read by the tests.
mkdir -p /var/log/journal
# Orla is not among the programs of this system yet, so that installing it is part of the test.

printf 'MODULES=(virtio_pci virtio_blk virtio_gpu ext4)\nBINARIES=()\nFILES=()\nHOOKS=(base systemd modconf block filesystems)\nCOMPRESSION="zstd"\n' > /etc/mkinitcpio.conf
version=$(ls /usr/lib/modules | head -1)
mkinitcpio -k "$version" -g /boot/initramfs.img
cp "/usr/lib/modules/$version/vmlinuz" /boot/vmlinuz
chmod 644 /boot/initramfs.img /boot/vmlinuz
