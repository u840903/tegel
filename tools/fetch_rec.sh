#!/bin/sh
# Copy rec.dat from a USB-connected Playdate into recordings/, then restart the game.
# Usage: tools/fetch_rec.sh [name]   (normally run through `make fetch-rec NAME=...`)
set -eu

NAME="${1:-$(date +%Y-%m-%d-%H%M)}"
SDK="${PLAYDATE_SDK_PATH:-$(grep -E '^[[:space:]]*SDKRoot' "$HOME/.Playdate/config" | head -n 1 | cut -c9-)}"
PDUTIL="$SDK/bin/pdutil"
VOLUME="/Volumes/PLAYDATE"
SRC="$VOLUME/Data/com.u840903.tegel/rec.dat"
DEST="recordings/$NAME.dat"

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

PORT="$(find_port)"
if [ -z "$PORT" ]; then
	echo "error: no Playdate found. Connect it with USB and unlock it." >&2
	exit 1
fi

echo "Playdate on $PORT: switching to data disk mode..."
"$PDUTIL" "$PORT" datadisk
wait_for "the PLAYDATE disk to mount" test -d "$VOLUME/Games"

status=0
if [ -f "$SRC" ]; then
	mkdir -p recordings
	cp "$SRC" "$DEST"
	echo "Copied to $DEST"
else
	echo "error: no recording at $SRC" >&2
	ls "$VOLUME/Data" >&2 || true
	status=1
fi

echo "Ejecting..."
diskutil eject "$VOLUME" >/dev/null

wait_for "the Playdate to reconnect" sh -c 'ls /dev/cu.usbmodemPD* >/dev/null 2>&1'
sleep 1
"$PDUTIL" "$(find_port)" run /Games/Tegel.pdx >/dev/null || true
exit $status
