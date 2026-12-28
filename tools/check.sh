#!/usr/bin/env bash
# Build Orla and run every check of the repository. Fails if any of them fails, after running them all.
#
# Usage: tools/check.sh [--quick]
#
# --quick leaves out the release and sanitizer builds. The proofs of stage 1 have their own projects and are not run
# here. Needs a Wayland desktop, because some tests start a nested KWin without a window. Changes only build/.
set -uo pipefail

cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." || exit 1
quick=false
case ${1-} in
    '') ;;
    --quick) quick=true ;;
    *) sed -n '2,8p' "$0"; exit 2 ;;
esac

qt_bin=/usr/lib/qt6/bin
modules=$PWD/build/dev/qml
export PYTHONDONTWRITEBYTECODE=1
logs=$(mktemp -d)
trap 'rm -rf -- "$logs"' EXIT
failed=()
names=()
pids=()

# Runs a check at the same time as the others, until finish is called.
start() {
    local name=$1
    shift
    (SECONDS=0; "$@" > "$logs/${#names[@]}" 2>&1; code=$?; echo "$SECONDS" > "$logs/${#names[@]}.time"; exit "$code") &
    names+=("$name")
    pids+=($!)
}

# Waits for what was started, in that order. Shows the output of a check only when it fails.
finish() {
    local i
    for i in "${!names[@]}"; do
        if wait "${pids[i]}"; then
            printf 'ok    %s (%ss)\n' "${names[i]}" "$(< "$logs/$i.time")"
        else
            failed+=("${names[i]}")
            printf 'FAIL  %s\n' "${names[i]}"
            sed 's/^/      /' "$logs/$i"
        fi
    done
    names=()
    pids=()
}

build() {
    cmake --preset "$1" && cmake --build --preset "$1"
}

# Every C++ file outside of the proofs of stage 1.
cpp_files() {
    find src apps examples qml tests/{calculator,calendar,clock,files,login,media,notes,notices,pictures,portals,qml,services,support,unit,visual} \
        -name '*.cpp' -o -name '*.h'
}

format() {
    cpp_files | xargs clang-format --dry-run -Werror
}

analyse_cpp() {
    cpp_files | grep '\.cpp$' | xargs -P "$(nproc)" -n 1 clang-tidy --quiet -p build/dev
}

# The build leaves the copy of a file that is no longer of the module, and qmllint would take it for one of it.
remove_old_copies() {
    local list folder file
    for list in "$modules"/Orla/*/qmldir; do
        folder=${list%/qmldir}
        find "$folder" -maxdepth 2 -name '*.qml' | while read -r file; do
            grep -q " ${file#"$folder"/}\$" "$list" || rm -- "$file"
        done
    done
}

# Any warning is a failure. Each module needs its own list of types to know its singletons.
analyse_qml() {
    local lock=src/lock/package/contents/lockscreen module
    # "--bare", or an Orla that is installed in this computer would be read in the place of the one of the build.
    local places=(--bare -I "$modules" -I "$("$qt_bin/qmake6" -query QT_INSTALL_QML)")
    remove_old_copies
    "$qt_bin/qmllint" -W 0 "${places[@]}" -i "$modules/Orla/qmldir" "$PWD"/qml/Orla/*.qml &&
        "$qt_bin/qmllint" -W 0 "${places[@]}" -i "$modules/Orla/Switcher/qmldir" "$PWD"/src/switcher/*.qml &&
        # Where the build put them, beside their C++ types and the rules that they share with the script of KWin.
        for module in "$modules"/Orla/*/qmldir; do
            find "${module%/qmldir}" -maxdepth 2 -name '*.qml' -exec \
                "$qt_bin/qmllint" -W 0 "${places[@]}" -i "$module" {} + || return
        done &&
        "$qt_bin/qmllint" -W 0 "${places[@]}" -i "$lock/qmldir" "$lock"/*.qml &&
        "$qt_bin/qmllint" -W 0 "${places[@]}" -i "$lock/scene/qmldir" "$lock"/scene/*.qml &&
        # KWin has no description of its own types.
        find kwin -name '*.qml' -exec "$qt_bin/qmllint" -W 0 "${places[@]}" --import disable --unresolved-type disable \
            --missing-property disable --required disable {} + &&
        "$qt_bin/qmllint" -W 0 "${places[@]}" -i "$modules/Orla/Gallery/qmldir" "$PWD"/examples/gallery/*.qml
}

# The proofs of stage 1 import the module from the sources, with a list of types written by hand.
module_types() {
    local types='^(singleton )?[A-Z][A-Za-z]* 1\.0 '
    diff <(grep -E "$types" qml/Orla/qmldir | sort) <(grep -E "$types" "$modules/Orla/qmldir" | sort)
}

# A file that its module does not list only fails when somebody opens it: qmllint finds it beside the others.
listed_files() {
    local file lists missing=0
    # Not through a pipe: grep leaves with the first line that it finds, and that would be a failure of the other side.
    lists=$(cat "$modules"/Orla/qmldir "$modules"/Orla/*/qmldir)
    while read -r file; do
        if ! grep -qE "[ /]${file##*/}\$" <<< "$lists"; then
            printf '%s is in no module\n' "$file"
            missing=1
        fi
    done < <(find src apps qml/Orla -name '*.qml' -not -path 'src/lock/package/*')
    return "$missing"
}

shell_syntax() {
    local script
    for script in tools/*.sh tests/support/*.sh packages/*.sh packages/*/PKGBUILD packages/orla-desktop/orla-fit; do
        bash -n "$script" || return
    done
}

# Also in files that git does not know yet. The frozen material and the text of the licenses are not ours to change.
white_space() {
    ! git grep -nIE --untracked '[[:blank:]]+$' -- ':!design' ':!referencias' ':!dados' ':!*-OFL.txt'
}

# As a person would build it, and then installed, updated and removed in a copy of this computer that is thrown away.
package() {
    local folder=$PWD/build/package
    mkdir -p "$folder"
    find "$folder" -maxdepth 1 -name '*.pkg.tar.zst' -delete
    packages/build.sh "$folder" && python3 -W ignore tests/package/test_package.py "$folder"/*.pkg.tar.zst
}

start 'development build' build dev
finish
if ! $quick; then
    # One after the other: each of them already uses every processor.
    start 'release build' build release
    finish
    start 'sanitizer build' build sanitize
    finish
fi

start 'C++ format' format
start 'C++ analysis' analyse_cpp
start 'QML analysis' analyse_qml
start 'list of types of the module' module_types
start 'files of the modules' listed_files
start 'derived icons' python3 tools/derive_icons.py --check
start 'translations' python3 tools/update_translations.py --check
start 'shell syntax' shell_syntax
start 'signing key' python3 -W ignore tests/package/test_signing_key.py
start 'nested session launcher' python3 tools/test_run_nested.py
start 'design baseline' python3 tools/validate-package.py
start 'white space' white_space
finish

# A few tests at a time: many nested sessions at once would make each other slow, and the results less reliable.
start 'tests' ctest --preset dev --parallel 6
finish
if ! $quick; then
    start 'tests, release' ctest --preset release --parallel 6
    finish
    start 'tests with sanitizers' ctest --preset sanitize --parallel 6
    finish
    start 'package' package
    finish
fi

if ((${#failed[@]})); then
    printf '\nFAIL: %s\n' "$(IFS=,; echo "${failed[*]}")"
    exit 1
fi
printf '\nPASS: every check.\n'
