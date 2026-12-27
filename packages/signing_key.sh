#!/usr/bin/env bash
# The key that people trust when they install Orla. Whoever has it can put any program in their computers.
#
# Usage: packages/signing_key.sh new [FOLDER]
#   Makes it, and asks for a new password. FOLDER, or ~/orla-signing-key, is what has to be copied to a safe place outside
#   this computer. ORLA_KEY_MAIL is the public address in it. With ORLA_REPOSITORY, it goes on with "give".
#
# Usage: ORLA_REPOSITORY=ACCOUNT/NAME packages/signing_key.sh give [FOLDER]
#   Keeps in the environment "packages" of GitHub what signs there: the password, and a part of the key that only signs.
#   When that leaks, the key can take it back and give another one.
#
# Usage: packages/signing_key.sh use
#   In a system that is thrown away: takes that part from ORLA_SIGNING_KEY and ORLA_SIGNING_PASSPHRASE, and says its
#   fingerprint.
set -euo pipefail
umask 077

fingerprint() {
    gpg --batch --with-colons --list-secret-keys | awk -F: '/^fpr/ { print $10; exit }'
}

# The password goes only through pipes: never to a file, to the screen or to the list of programs.
ask() {
    printf '%s' "$1" >&2
    IFS= read -rs "$2"
    printf '\n' >&2
}

with_password() {
    gpg --quiet --batch --pinentry-mode loopback --passphrase-fd 3 "$@" 3< <(printf '%s\n' "$password") < /dev/null
}

give() {
    # The agent forgets what it knew, so that this proves the password before it goes.
    gpgconf --kill gpg-agent
    with_password --detach-sign --output /dev/null
    gh secret set ORLA_SIGNING_KEY --repo "$ORLA_REPOSITORY" --env packages < "$folder/github-secret.asc"
    printf '%s' "$password" | gh secret set ORLA_SIGNING_PASSPHRASE --repo "$ORLA_REPOSITORY" --env packages
    echo "GitHub can sign now, in $ORLA_REPOSITORY."
}

folder=${2:-$HOME/orla-signing-key}
case ${1:-} in
    new)
        if [[ -e $folder ]]; then
            echo "It is there already: $folder" >&2
            exit 1
        fi
        : "${ORLA_KEY_MAIL:?The public address of the key, as the noreply one of GitHub}"
        while true; do
            ask "New password, with 12 characters or more: " password
            ask "Again: " again
            if [[ $password != "$again" ]]; then
                echo "They are not the same." >&2
            elif ((${#password} < 12)); then
                echo "It is too short." >&2
            else
                break
            fi
        done
        mkdir -p "$folder/gnupg"
        export GNUPGHOME=$folder/gnupg
        trap 'gpgconf --kill all' EXIT
        # The key itself only gives and takes the rights of its parts.
        with_password --quick-generate-key "Orla Desktop <$ORLA_KEY_MAIL>" ed25519 cert never
        key=$(fingerprint)
        with_password --quick-add-key "$key" ed25519 sign never
        gpg --batch --armor --output "$folder/orla.asc" --export "$key"
        with_password --armor --output "$folder/github-secret.asc" --export-secret-subkeys "$key"
        cp "$GNUPGHOME/openpgp-revocs.d/$key.rev" "$folder/revocation.asc"
        printf '\nFingerprint, for docs/instalar.md: %s\nCopy this folder to a safe place, and never to the repository: %s\n' "$key" "$folder"
        [[ -z ${ORLA_REPOSITORY:-} ]] || give
        ;;
    give)
        : "${ORLA_REPOSITORY:?The repository in GitHub, as ACCOUNT/NAME}"
        export GNUPGHOME=$folder/gnupg
        trap 'gpgconf --kill all' EXIT
        ask "Password of the key: " password
        give
        ;;
    use)
        [[ ${CI:-} == true ]] || { echo "Only in a system that is thrown away." >&2; exit 1; }
        : "${ORLA_SIGNING_KEY:?The secret is not set in GitHub}" "${ORLA_SIGNING_PASSPHRASE:?The secret is not set in GitHub}"
        home=${GNUPGHOME:-$HOME/.gnupg}
        mkdir -p "$home"
        gpg --quiet --batch --import <<< "$ORLA_SIGNING_KEY"
        # Signs once, so that the agent knows the password when repo-add calls gpg by itself.
        printf 'default-cache-ttl 7200\nmax-cache-ttl 7200\n' > "$home/gpg-agent.conf"
        gpgconf --kill gpg-agent
        password=$ORLA_SIGNING_PASSPHRASE
        with_password --detach-sign --output /dev/null
        fingerprint
        ;;
    *)
        sed -n '4,14s/^# \{0,1\}//p' "$0" >&2
        exit 2
        ;;
esac
