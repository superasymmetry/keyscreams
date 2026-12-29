#!/bin/sh
set -eu
cd "$(dirname "$0")"

if [ "$(id -u)" = 0 ]; then
    echo "Run ./install.sh as your desktop user so PipeWire works." >&2
    exit 1
fi
command -v pw-play >/dev/null || { echo "Install pw-play first." >&2; exit 1; }

unit="$HOME/.config/systemd/user/keysounds.service"
config="$HOME/.config/keyscreams/config"
rule=70-keyscreams.rules

cc -O2 -Wall -Wextra main.c -o keysounds

# Keep the original setup working without sourcing a config as shell code.
if grep -Fqx "EnvironmentFile=%h/.config/config" "$unit.d/keysounds.conf" 2>/dev/null; then
    config="$HOME/.config/config"
fi
if ! grep -qs '^sound=' "$config"; then
    echo "Run ./config.sh path/to/sound.wav first." >&2
    exit 1
fi

if ! cmp -s "$rule" "/etc/udev/rules.d/$rule"; then
    echo "Installing keyboard access for all apps of the active local user."
    sudo install -m644 "$rule" /etc/udev/rules.d/
    sudo udevadm control --reload-rules
    sudo udevadm trigger --action=change --subsystem-match=input --property-match=ID_INPUT_KEYBOARD=1 --settle
fi

install -Dm755 keysounds "$HOME/.local/bin/keysounds"
install -Dm755 config.sh "$HOME/.local/bin/keyscreams"
if [ ! -e "$unit" ]; then
    install -Dm644 keysounds.service "$unit"
fi
systemctl --user daemon-reload
systemctl --user enable keysounds.service
systemctl --user restart keysounds.service
echo "Keysounds started and enabled at login. Sound config is $config"
