#!/usr/bin/env bash
# Copies the last commit to the public repository, as one commit there. The history of this one stays here: it has private
# addresses, and a part of the prototype that nobody may hand out. .gitattributes says what does not go. Sends nothing.
#
# Usage: ORLA_PUBLIC_MAIL=ADDRESS tools/public_copy.sh FOLDER MESSAGE
set -euo pipefail

root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
folder=$1
message=$2
: "${ORLA_PUBLIC_MAIL:?The public address for the commits, as the noreply one of GitHub}"
if [[ -n $(git -C "$root" status --porcelain) ]]; then
    echo "There are changes without a commit." >&2
    exit 1
fi
if [[ ! -e $folder/.git ]]; then
    git init --quiet --initial-branch main "$folder"
fi
folder=$(cd -- "$folder" && pwd)
if [[ $folder == "$root" || -n $(git -C "$folder" status --porcelain) ]]; then
    echo "This is not a clean copy: $folder" >&2
    exit 1
fi
git -C "$folder" config user.name "Orla Desktop"
git -C "$folder" config user.email "$ORLA_PUBLIC_MAIL"
git -C "$folder" config commit.gpgsign false

git -C "$folder" rm --quiet -r --ignore-unmatch . > /dev/null
git -C "$root" archive HEAD | tar --extract --directory "$folder"
git -C "$folder" add --all --force

# What says who works here. The public name of the account is not a secret, so only these.
for secret in "$(git -C "$root" config user.email)" "$HOME" "claude.ai/code/""session"; do
    if git -C "$folder" grep --cached -nIF -- "$secret" >&2; then
        echo "This is private: $secret" >&2
        git -C "$folder" reset --quiet
        exit 1
    fi
done
if [[ -e $folder/design/support.js || -d $folder/referencias ]]; then
    echo "The prototype does not go." >&2
    exit 1
fi
git -C "$folder" diff --cached --quiet || git -C "$folder" commit --quiet --message "$message"
git -C "$folder" log --oneline --format='%h %an <%ae> %s' -1
