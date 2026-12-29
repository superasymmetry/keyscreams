#!/bin/sh
set -eu

fail() {
    echo "$1" >&2
    exit 1
}

# systemd cannot stop copies launched directly from a terminal.
stop_manual_copies() {
    project=$(realpath "$(dirname "$0")")
    for pid in $(pgrep -u "$(id -u)" -x keysounds); do
        exe=$(readlink "/proc/$pid/exe") || continue
        case "${exe% (deleted)}" in
            "$project/keysounds"|"$HOME/.local/bin/keysounds")
                kill -TERM "$pid"
                echo "Stopped manual copy (PID $pid)."
                ;;
        esac
    done
}

usage="Usage: ./config.sh path/to/sound.wav | --start | --stop | --enable | --disable"
[ "$#" -eq 1 ] || fail "$usage"
case "$1" in
    --start)   exec systemctl --user start keysounds.service ;;
    --enable)  exec systemctl --user enable --now keysounds.service ;;
    --stop|--disable)
        if [ "$1" = --disable ]; then
            systemctl --user disable --now keysounds.service
        else
            systemctl --user stop keysounds.service
        fi
        stop_manual_copies
        exit 0
        ;;
    --help|-h) echo "$usage"; exit 0 ;;
    --*)       fail "$usage" ;;
esac

# Check the WAV file before changing any settings.
[ -f "$1" ] && [ -r "$1" ] || fail "Cannot read file: $1"
sound=$(realpath -- "$1")
type=$(file -b --mime-type -- "$sound")
case "$type" in
    audio/x-wav|audio/wav|audio/vnd.wave) ;;
    *) fail "Expected a WAV file." ;;
esac

# Older installations use ~/.config/config.
service="$HOME/.config/systemd/user/keysounds.service"
override="$service.d/keysounds.conf"
config="$HOME/.config/keyscreams/config"
if grep -Fqx "EnvironmentFile=%h/.config/config" "$override" 2>/dev/null; then
    config="$HOME/.config/config"
fi

# Keep other settings and replace only the sound path.
mkdir -p "$(dirname "$config")"
temp=$(mktemp "$config.XXXXXX")
trap 'rm -f "$temp"' EXIT
if [ -f "$config" ]; then
    awk '!/^sound=/' "$config" > "$temp"
fi

# Escape quotes and backslashes for systemd.
escaped=$(printf '%s' "$sound" | sed 's/["\\]/\\&/g')
printf 'sound="%s"\n' "$escaped" >> "$temp"
mv "$temp" "$config"
echo "Saved $sound in $config"

if [ -f "$service" ]; then
    systemctl --user try-restart keysounds.service
fi
