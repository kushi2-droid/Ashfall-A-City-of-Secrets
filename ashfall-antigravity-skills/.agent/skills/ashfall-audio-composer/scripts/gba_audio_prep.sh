#!/usr/bin/env bash
# Convert a generated music file into a GBA Direct Sound loop sample and report its ROM cost.
# Usage: gba_audio_prep.sh <input.mp3|wav> <cue_id> [seconds=20] [rate=13379] [out_dir=assets/audio/gba]
#   rate must be a Maxmod mixing rate; the bible uses 13379 or 16384 Hz.
# Output: <out_dir>/<cue_id>.wav  (mono, 8-bit unsigned PCM, trimmed to <seconds>), then
# feed it to mmutil/Maxmod in your devkitPro build. Cost = seconds x rate bytes.
# Loop point: AI output is not guaranteed to loop; fade/trim and audition the seam yourself.
set -eu
IN="${1:-}"; ID="${2:-}"; SECS="${3:-20}"; RATE="${4:-13379}"; OUT="${5:-assets/audio/gba}"

if [ -z "$IN" ] || [ -z "$ID" ] || [ ! -f "$IN" ]; then
  echo "usage: $0 <input.mp3|wav> <cue_id> [seconds=20] [rate=13379] [out_dir]" >&2; exit 2
fi
case "$RATE" in 13379|16384) ;; *) echo "WARN: $RATE Hz is not the bible's 13379/16384 Hz" >&2;; esac
command -v ffmpeg >/dev/null 2>&1 || { echo "ffmpeg not found; install it to convert audio." >&2; exit 3; }

mkdir -p "$OUT"
DEST="$OUT/$ID.wav"
# short fade-out so the loop seam does not click; highpass removes DC/rumble that wastes 8-bit range
ffmpeg -y -loglevel error -i "$IN" -t "$SECS" -ac 1 -ar "$RATE" \
  -af "highpass=f=30,loudnorm=I=-18:TP=-2,afade=t=out:st=$(python3 -c "print(max(0,$SECS-0.25))"):d=0.25" \
  -c:a pcm_u8 "$DEST"

BYTES=$(stat -c %s "$DEST")
echo "wrote $DEST  ($BYTES bytes, ${SECS}s @ ${RATE} Hz, 8-bit mono)"

# running total of everything in the out dir vs the bible's soundtrack budget (1.5 MB)
TOTAL=$(find "$OUT" -name '*.wav' -exec stat -c %s {} + | awk '{s+=$1} END {print s+0}')
LIMIT=1572864
echo "PCM in $OUT: $TOTAL bytes of $LIMIT budget ($(( TOTAL * 100 / LIMIT ))%)"
[ "$TOTAL" -gt "$LIMIT" ] && echo "OVER the 1.5 MB soundtrack budget: shorten loops, lower the rate, or move cues to tracker format."
exit 0
