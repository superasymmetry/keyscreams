#!/bin/sh
set -eu

fail() {
    echo "$1" >&2
    exit 1
}

usage="Usage: ./config.sh path/to/sound.wav | --start | --stop | --enable | --disable"
[ "$#" -eq 1 ] || fail "$usage"
case "$1" in
    --start)   exec systemctl --user start keysounds.service ;;
    --stop)    exec systemctl --user stop keysounds.service ;;
    --enable)  exec systemctl --user enable --now keysounds.service ;;
    --disable) exec systemctl --user disable --now keysounds.service ;;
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
if cmp -s "$(dirname "$0")/keysounds.conf" "$override"; then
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
