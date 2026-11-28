#!/bin/sh
# Copy Tegel.pdx to a USB-connected Playdate and start it.
# Usage: tools/install.sh [path/to/Game.pdx]   (normally run through `make install`)
set -eu

PDX="${1:-Tegel.pdx}"
NAME="$(basename "$PDX")"
SDK="${PLAYDATE_SDK_PATH:-$(grep -E '^[[:space:]]*SDKRoot' "$HOME/.Playdate/config" | head -n 1 | cut -c9-)}"
PDUTIL="$SDK/bin/pdutil"
VOLUME="/Volumes/PLAYDATE"

find_port() {
	ls /dev/cu.usbmodemPD* 2>/dev/null | head -n 1 || true
}

wait_for() {   # wait_for <description> <test command...>
	what="$1"; shift
	i=0
	until "$@"; do
		i=$((i + 1))
		if [ "$i" -gt 60 ]; then
			echo "error: timed out waiting for $what" >&2
			exit 1
		fi
		sleep 0.5
	done
}

[ -d "$PDX" ] || { echo "error: $PDX not found; run make first" >&2; exit 1; }

PORT="$(find_port)"
if [ -z "$PORT" ]; then
	echo "error: no Playdate found. Connect it with USB and unlock it." >&2
	exit 1
fi

echo "Playdate on $PORT: switching to data disk mode..."
"$PDUTIL" "$PORT" datadisk
wait_for "the PLAYDATE disk to mount" test -d "$VOLUME/Games"

echo "Copying $NAME..."
rm -rf "$VOLUME/Games/$NAME"
cp -R "$PDX" "$VOLUME/Games/$NAME"

echo "Ejecting..."
diskutil eject "$VOLUME" >/dev/null

wait_for "the Playdate to reconnect" sh -c 'ls /dev/cu.usbmodemPD* >/dev/null 2>&1'
sleep 1
PORT="$(find_port)"

echo "Starting $NAME..."
"$PDUTIL" "$PORT" run "/Games/$NAME"
echo "Done."
