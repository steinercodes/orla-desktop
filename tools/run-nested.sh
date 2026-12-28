#!/usr/bin/env bash
# Start an experimental nested KWin window without replacing the parent session.
set -euo pipefail

die() { printf 'Error: %s\n' "$*" >&2; exit 1; }

usage() {
    cat <<'HELP'
Usage: bash tools/run-nested.sh [--check] [--width N] [--height N] [--client /path/to/executable]
                                [--plugin-path DIRECTORY] [--data-path DIRECTORY]
                                [--qml-path DIRECTORY] [--xwayland]
                                [--global-shortcuts] [--outputs N] [--virtual [--scale N]]
                                [--profile NAME] [--defaults DIRECTORY] [--private-home]
                                [--services none|simulated|inherited|host]
Runs windowed KWin under an existing Wayland session. No sudo, installation,
system services or compositor replacement. Without a client the window is empty.
--plugin-path loads Qt and KWin plugins from a project directory, --data-path the
scripts of KWin and --qml-path the QML modules that they import. --xwayland starts
a separate X server for X11 applications. --global-shortcuts lets the nested KWin use
global shortcuts; the parent desktop still receives its own first. --outputs simulates
1 to 3 monitors, each in its own window. --virtual draws in memory without any window,
for automated tests; it needs --client and ends with it. --scale only works there.
--profile keeps the settings and data of the session in .orla-dev/profile.NAME for the
next time. --defaults is a project directory with settings that are used where the session
has none of its own. --private-home gives its programs a home directory of their own too.
--services chooses the sound server and the system bus of its programs: none, which is the
default, simulated devices, the ones that the variables of the caller lead to, or those of
this computer, which its programs could then change.
HELP
}

width=1440
height=900
client=
plugin_path=
data_path=
qml_path=
xwayland=false
global_shortcuts=false
outputs=1
virtual=false
scale=
profile=
defaults=
private_home=false
services=none
check_only=false
while (($#)); do
    case "$1" in
        --check) check_only=true; shift ;;
        --width) (($# >= 2)) || die "Missing width"; width=$2; shift 2 ;;
        --height) (($# >= 2)) || die "Missing height"; height=$2; shift 2 ;;
        --client) (($# >= 2)) || die "Missing client"; client=$2; shift 2 ;;
        --plugin-path) (($# >= 2)) || die "Missing plugin path"; plugin_path=$2; shift 2 ;;
        --data-path) (($# >= 2)) || die "Missing data path"; data_path=$2; shift 2 ;;
        --qml-path) (($# >= 2)) || die "Missing QML path"; qml_path=$2; shift 2 ;;
        --xwayland) xwayland=true; shift ;;
        --global-shortcuts) global_shortcuts=true; shift ;;
        --outputs) (($# >= 2)) || die "Missing number of outputs"; outputs=$2; shift 2 ;;
        --virtual) virtual=true; shift ;;
        --scale) (($# >= 2)) || die "Missing scale"; scale=$2; shift 2 ;;
        --profile) (($# >= 2)) || die "Missing profile name"; profile=$2; shift 2 ;;
        --defaults) (($# >= 2)) || die "Missing directory of defaults"; defaults=$2; shift 2 ;;
        --private-home) private_home=true; shift ;;
        --services) (($# >= 2)) || die "Missing services"; services=$2; shift 2 ;;
        --help|-h) usage; exit 0 ;;
        *) die "Unsupported argument: $1" ;;
    esac
done

((EUID != 0)) || die "Run as your regular desktop user, not root."
[[ $width =~ ^[1-9][0-9]{2,3}$ && $height =~ ^[1-9][0-9]{2,3}$ ]] ||
    die "Width and height must be integers between 100 and 9999."
[[ $outputs =~ ^[1-3]$ ]] || die "Outputs must be an integer between 1 and 3."
[[ -z $scale || $scale =~ ^[1-3](\.[0-9]{1,2})?$ ]] || die "Scale must be a number between 1 and 3.99."
[[ -z $scale ]] || $virtual || die "The scale can only be set in virtual mode."
[[ -z $profile || $profile =~ ^[a-z][a-z0-9-]{0,30}$ ]] ||
    die "A profile name has only small letters, digits and hyphens."
[[ $services =~ ^(none|simulated|inherited|host)$ ]] || die "Services are none, simulated, inherited or host."
[[ -n $client ]] || ! $virtual || die "Virtual mode needs a client, so that the invisible session ends with it."
[[ -n ${WAYLAND_DISPLAY:-} && -n ${XDG_RUNTIME_DIR:-} ]] ||
    die "Launch from a terminal inside your existing Wayland desktop."
[[ -d $XDG_RUNTIME_DIR && -O $XDG_RUNTIME_DIR ]] ||
    die "Invalid or unowned XDG_RUNTIME_DIR."
host_display=$WAYLAND_DISPLAY
host_socket=$host_display
[[ $host_socket = /* ]] || host_socket=$XDG_RUNTIME_DIR/$host_socket
[[ -S $host_socket ]] || die "Parent Wayland socket does not exist."

root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd -P)
bus_config=$root/tools/nested-session-bus.conf
[[ -f $bus_config ]] || die "Missing private bus configuration: $bus_config"
kwin=$(command -v kwin_wayland) || die "kwin_wayland not installed; review dependencies first."
bus=$(command -v dbus-run-session) || die "dbus-run-session not installed."
help=$("$kwin" --help) || die "Could not inspect KWin arguments."

require_flag() {
    grep -Eq -- "(^|[[:space:],])--$1([[:space:]=,]|$)" <<< "$help" ||
        die "Installed KWin does not advertise --$1; stop and review its version."
}
for flag in wayland-display socket width height no-lockscreen no-global-shortcuts; do
    require_flag "$flag"
done

args=(--width "$width" --height "$height" --no-lockscreen)
if $virtual; then
    require_flag virtual
    args+=(--virtual)
else
    args+=(--wayland-display "$host_display")
fi
if [[ -n $scale ]]; then
    require_flag scale
    args+=(--scale "$scale")
fi
if ((outputs > 1)); then
    require_flag output-count
    args+=(--output-count "$outputs")
fi
$global_shortcuts || args+=(--no-global-shortcuts)
if grep -Eq -- '(^|[[:space:],])--no-kactivities([[:space:]=,]|$)' <<< "$help"; then
    args+=(--no-kactivities)
fi
# Without this the nested keyboard falls back to a US layout. Only reads org.freedesktop.locale1.
if grep -Eq -- '(^|[[:space:],])--locale1([[:space:]=,]|$)' <<< "$help"; then
    args+=(--locale1)
fi
if [[ -n $client ]]; then
    require_flag exit-with-session
    client=$(realpath -e -- "$client") || die "Client path does not exist."
    [[ -f $client && -x $client && $client =~ ^/[[:alnum:]_./+-]+$ ]] ||
        die "Client must be an executable path without spaces or shell characters."
fi
service_names=(PULSE_SERVER PULSE_RUNTIME_PATH PIPEWIRE_REMOTE PIPEWIRE_RUNTIME_DIR DBUS_SYSTEM_BUS_ADDRESS)
if [[ $services == inherited ]]; then
    for name in "${service_names[@]}"; do
        [[ -n ${!name-} ]] || die "The caller did not say where its services are: $name."
    done
fi

# Prints the whole path. A colon would add a second directory to the variables that receive it.
project_directory() {
    local path
    path=$(realpath -e -- "$2") || die "$1 does not exist."
    [[ -d $path && $path = "$root"/* && $path != *:* ]] ||
        die "$1 must be a directory inside the project, without colons."
    printf '%s' "$path"
}
[[ -z $plugin_path ]] || plugin_path=$(project_directory 'Plugin path' "$plugin_path")
[[ -z $data_path ]] || data_path=$(project_directory 'Data path' "$data_path")
[[ -z $qml_path ]] || qml_path=$(project_directory 'QML path' "$qml_path")
[[ -z $defaults ]] || defaults=$(project_directory 'Defaults' "$defaults")
if $xwayland; then
    require_flag xwayland
    args+=(--xwayland)
fi

socket="orla-dev-${UID}-${BASHPID}-${RANDOM}"
[[ ! -e $XDG_RUNTIME_DIR/$socket && ! -L $XDG_RUNTIME_DIR/$socket ]] ||
    die "Nested socket already exists."
args+=(--socket "$socket")

printf 'Parent: %s\nNested socket: %s\nSize: %sx%s\n'     "$host_display" "$socket" "$width" "$height"
if $check_only; then
    printf 'Preflight passed; no compositor started.\n'
    exit 0
fi

work_dir=$root/.orla-dev
[[ ! -L $work_dir ]] || die "Refusing symbolic-link development directory."
umask 077
mkdir -p -- "$work_dir"
if [[ -n $profile ]]; then
    session_dir=$work_dir/profile.$profile
    [[ ! -L $session_dir ]] || die "Refusing symbolic-link profile."
    mkdir -p -- "$session_dir"
    # KWin inherits it, so the profile stays locked until the session ends.
    exec {profile_lock}< "$session_dir"
    flock --nonblock "$profile_lock" || die "Another session is using this profile."
else
    session_dir=$(mktemp -d "$work_dir/session.XXXXXXXX")
fi
mkdir -p -- "$session_dir"/{config,data,cache,state,home}
printf 'Session files: %s\n' "$session_dir"
printf 'Experimental preview only; the main desktop remains responsible for locking.\n'

# Preserve the parent socket and runtime path, but isolate ordinary session files and services.
# The GPU, home directory and user privileges are NOT sandboxed.
unset SESSION_MANAGER KDE_FULL_SESSION KDE_SESSION_VERSION DESKTOP_SESSION       QT_QPA_PLATFORMTHEME QT_STYLE_OVERRIDE QT_PLUGIN_PATH QML_IMPORT_PATH QML2_IMPORT_PATH
# An installed Orla gives these to its programs. The first one is where the person keeps the preferences of KWin.
unset ORLA_COMPOSITOR_CONFIG ORLA_HEARTBEAT QT_WAYLAND_RECONNECT
# Without these, a client that fails on Wayland cannot fall back to the host X server.
unset DISPLAY XAUTHORITY
[[ -z $plugin_path ]] || export QT_PLUGIN_PATH="$plugin_path"
[[ -z $qml_path ]] || export QML_IMPORT_PATH="$qml_path"
[[ -z $data_path ]] || export XDG_DATA_DIRS="$data_path:${XDG_DATA_DIRS:-/usr/local/share:/usr/share}"
[[ -z $defaults ]] || export XDG_CONFIG_DIRS="$defaults:${XDG_CONFIG_DIRS:-/etc/xdg}"
export XDG_CONFIG_HOME="$session_dir/config"
export XDG_DATA_HOME="$session_dir/data"
export XDG_CACHE_HOME="$session_dir/cache"
export XDG_STATE_HOME="$session_dir/state"
if $private_home; then
    export HOME="$session_dir/home"
    cd -- "$HOME"
fi
export XDG_CURRENT_DESKTOP=OrlaDev
export ORLA_DEVELOPMENT=1
# With "host" the programs also may do what only makes sense with the devices of the computer.
ORLA_SERVICE_MODE=mock
[[ $services != host ]] || ORLA_SERVICE_MODE=host
export ORLA_SERVICE_MODE

# KWin only reads the keyboard layout from the system bus. Its programs get the services that were chosen.
kwin_environment=()
if [[ $services != host ]]; then
    kwin_environment=(env -u DBUS_SYSTEM_BUS_ADDRESS)
    [[ $services == inherited || -z ${DBUS_SYSTEM_BUS_ADDRESS-} ]] ||
        kwin_environment=(env "DBUS_SYSTEM_BUS_ADDRESS=$DBUS_SYSTEM_BUS_ADDRESS")
fi
case $services in
    none)
        nowhere=$session_dir/no-service
        export PULSE_SERVER="unix:$nowhere" PULSE_RUNTIME_PATH="$nowhere" PIPEWIRE_REMOTE="$nowhere" \
            PIPEWIRE_RUNTIME_DIR="$nowhere" DBUS_SYSTEM_BUS_ADDRESS="unix:path=$nowhere" ;;
    simulated)
        coproc SERVICES {
            # They end a moment after the session, which would keep its profile from the next one.
            [[ -z ${profile_lock-} ]] || exec {profile_lock}<&-
            exec python3 "$root/tests/support/simulated_services.py"
        }
        # Bash forgets the names of these as soon as the program ends. The services end when the last program of the
        # session closes their input. A copy made with ">&" would be closed as soon as this script becomes that session,
        # like the one that it is made of.
        # shellcheck disable=SC2034
        [[ -n ${SERVICES[0]-} && -n ${SERVICES[1]-} ]] &&
            exec {services_output}<&"${SERVICES[0]}" {services_input}> "/proc/self/fd/${SERVICES[1]}" ||
            die "The simulated services did not start."
        ready=false
        while IFS='=' read -r name value <&"$services_output"; do
            [[ -n $name ]] || { ready=true; break; }
            [[ "$name=$value" != "ORLA_SERVICE_MODE=$ORLA_SERVICE_MODE" ]] || continue
            [[ " ${service_names[*]} " == *" $name "* ]] || die "Unexpected answer of the simulated services."
            export "$name=$value"
        done
        $ready || die "The simulated services did not start."
        exec {services_output}<&- ;;
esac
if [[ -n $client ]]; then
    # KWin runs it with its own environment.
    {
        printf '#!/usr/bin/env bash\n'
        if [[ $services != host ]]; then
            for name in "${service_names[@]}"; do
                printf 'export %s=%q\n' "$name" "${!name}"
            done
        fi
        printf 'exec %q\n' "$client"
    } > "$session_dir/client.sh"
    chmod u+x "$session_dir/client.sh"
    args+=(--exit-with-session "$session_dir/client.sh")
fi
exec "$bus" --config-file="$bus_config" -- "${kwin_environment[@]}" "$kwin" "${args[@]}"
