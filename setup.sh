#!/bin/sh
set -eu

setup() {
    if [ "$(id -u)" = 0 ]; then
        echo "Run setup as your desktop user, without sudo." >&2
        exit 1
    fi
    for tool in cc file pw-play systemctl udevadm pgrep; do
        command -v "$tool" >/dev/null || { echo "Missing $tool" >&2; exit 1; }
    done

    # Use the local checkout when invoked as ./setup.sh.
    if [ "${0##*/}" = setup.sh ] && [ -f "$(dirname "$0")/install.sh" ]; then
        src=$(dirname "$0")
    else
        src=$(mktemp -d)
        trap 'rm -rf "$src"' EXIT
        git clone --depth 1 https://github.com/superasymmetry/keyscreams.git "$src"
    fi

    sound=${1:-}
    if [ -z "$sound" ]; then
        printf 'Path to your WAV file: ' >/dev/tty
        IFS= read -r sound </dev/tty
    fi
    sh "$src/config.sh" "$(realpath -e -- "$sound")"
    sh "$src/install.sh"
}

setup "$@"
