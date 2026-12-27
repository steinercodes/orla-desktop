#!/usr/bin/env bash
# The repository of packages, kept as the files of one release of GitHub, named as the architecture. It has no limit of
# size, and pacman reads it as any other server. Needs gh, with GH_REPO and GH_TOKEN.
#
# Usage: packages/github_repository.sh download FOLDER    what people have now, for packages/repository.sh
#        packages/github_repository.sh upload FOLDER      what is new in it. This publishes.
set -euo pipefail

name=x86_64
place=$2/$name
releases=$(gh release list --limit 200 --json tagName --jq '.[].tagName')
is_there=false
if grep -qx "$name" <<< "$releases"; then
    is_there=true
fi

case $1 in
    download)
        mkdir -p "$place"
        if $is_there; then
            gh release download "$name" --dir "$place"
            # To know afterwards what is new.
            (cd "$place" && sha256sum -- *) > "$2/published"
        fi
        ;;
    upload)
        if ! $is_there; then
            gh release create "$name" --latest=false --title "Repositório do pacman" \
                --notes "Os pacotes, para o pacman. Como instalar: docs/instalar.md. O código de cada um está na marca v de mesmo número."
        fi
        touch "$2/published"
        mapfile -t new < <(cd "$place" && sha256sum -- * | grep -vxFf "$2/published" | sed 's/^[0-9a-f]* [ *]//')
        # The lists last: they never name a package that is not there yet.
        for kind in packages lists; do
            files=()
            for file in "${new[@]}"; do
                case $file in
                    orla.db* | orla.files*) [[ $kind == lists ]] && files+=("$place/$file") ;;
                    *) [[ $kind == packages ]] && files+=("$place/$file") ;;
                esac
            done
            ((${#files[@]} == 0)) || gh release upload "$name" --clobber "${files[@]}"
        done
        ;;
    *)
        exit 2
        ;;
esac
