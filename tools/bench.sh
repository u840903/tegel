#!/bin/sh
# Wait for the bench build (started by tools/install.sh) to finish its run,
# then copy bench.txt from the Playdate into bench/<date>.txt and print it.
# Usage: tools/bench.sh   (normally run through `make bench`)
set -eu

SDK="${PLAYDATE_SDK_PATH:-$(grep -E '^[[:space:]]*SDKRoot' "$HOME/.Playdate/config" | head -n 1 | cut -c9-)}"
PDUTIL="$SDK/bin/pdutil"
VOLUME="/Volumes/PLAYDATE"
SRC="$VOLUME/Data/com.u840903.tegel/bench.txt"
DEST="bench/$(date +%Y-%m-%d-%H%M).txt"
RUN_SECONDS="${BENCH_WAIT:-80}"   # title, serve, 1 s settling, 60 s measured, margin

find_port() {
	ls /dev/cu.usbmodemPD* 2>/dev/null | head -n 1 || true
}

volume_ready() {
	[ -d "$VOLUME/Games" ] && return 0
	part="$(diskutil list external 2>/dev/null | awk '/PLAYDATE/ {print $NF; exit}')"
	[ -n "$part" ] && diskutil mount "$part" >/dev/null 2>&1
	[ -d "$VOLUME/Games" ]
}

echo "Bench running on the Playdate; waiting $RUN_SECONDS s..."
sleep "$RUN_SECONDS"

PORT="$(find_port)"
[ -n "$PORT" ] || { echo "error: no Playdate found" >&2; exit 1; }
"$PDUTIL" "$PORT" datadisk
i=0
until volume_ready; do
	i=$((i + 1)); [ "$i" -gt 180 ] && { echo "error: the PLAYDATE disk did not mount" >&2; exit 1; }
	sleep 0.5
done

status=0
if [ -f "$SRC" ]; then
	mkdir -p bench
	cp "$SRC" "$DEST"
	rm -f "$SRC"
	echo "Copied to $DEST:"
	cat "$DEST"
else
	echo "error: no bench.txt yet (the run may need longer: BENCH_WAIT=120)" >&2
	status=1
fi
diskutil eject "$VOLUME" >/dev/null
i=0
until ls /dev/cu.usbmodemPD* >/dev/null 2>&1; do
	i=$((i + 1)); [ "$i" -gt 120 ] && break
	sleep 0.5
done
exit $status
