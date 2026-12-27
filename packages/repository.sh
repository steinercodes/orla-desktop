#!/usr/bin/env bash
# Puts packages of Orla in a signed repository of pacman, in a folder that any server of files can show. Publishes nothing.
#
# Usage: packages/repository.sh KEY FOLDER PACKAGE...
#
# KEY is the fingerprint of a key of GnuPG that this account has the secret part of. FOLDER is what goes to the server:
# what is there already stays, so that people can go back to an older package. docs/distribuicao.md has the whole way.
set -euo pipefail

if (($# < 3)); then
    sed -n '4s/^# //p' "$0" >&2
    exit 2
fi
key=$1
folder=$2
shift 2
gpg --batch --list-secret-keys "$key" > /dev/null
# What was built only for this computer may not open in others, and tells the name of who built it. In a system made only to
# build, here or at GitHub, it is always in the folder of "builder", and packages/build.sh gives it a name of its own.
for package in "$@"; do
    if ! bsdtar -xOf "$package" .BUILDINFO | grep -xE 'builddir = /home/builder/work(\.[A-Za-z0-9]+)?' > /dev/null; then
        echo "Not made in a system of its own, as packages/build.sh --clean does: $package" >&2
        exit 1
    fi
done
for package in "$@"; do
    file=$folder/x86_64/$(basename -- "$package")
    if [[ -e $file ]] && ! cmp -s "$package" "$file"; then
        echo "There is another package with this name. Build it with another ORLA_RELEASE: $file" >&2
        exit 1
    fi
done
mkdir -p "$folder/x86_64"
gpg --batch --yes --armor --output "$folder/x86_64/orla.asc" --export "$key"
for package in "$@"; do
    file=$folder/x86_64/$(basename -- "$package")
    [[ -e $file ]] || cp "$package" "$file"
    gpg --batch --yes --local-user "$key" --detach-sign --output "$file.sig" "$file"
    repo-add --quiet --sign --key "$key" --verify "$folder/x86_64/orla.db.tar.zst" "$file"
done
# Many servers of files have no links.
for name in orla.db orla.files; do
    for end in "" .sig; do
        cp --remove-destination "$folder/x86_64/$name.tar.zst$end" "$folder/x86_64/$name$end"
    done
done
rm -f "$folder"/x86_64/*.old "$folder"/x86_64/*.old.sig
gpg --batch --with-colons --fingerprint "$key" | awk -F: '/^fpr/ { print "Ready. People compare this fingerprint: " $10; exit }'
