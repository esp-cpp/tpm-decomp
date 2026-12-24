#!/bin/bash
# DISC=<disc.bin> replay.sh FILE...: calls that check.sh has kept (KEEP=64: build/rv-bench/check/<case>/keep.bin), again with
# the C as it is now: what differs, and the instructions of both. Not for C that calls what is still the game's code: none is there.
#   IGNORE as check.sh's; DUMP=1: the first call that differs (build/rv-bench/replay/dump*); CFL: more for the build; NOBUILD=1
H=$(cd "$(dirname "$0")" && pwd); D=$(cd "$H/../../.." && pwd); W=${WORK:-$D/build/rv-bench}; R=$W/replay; mkdir -p "$R"
[ -n "$NOBUILD" ] || WORK=$W "$H/build.sh" rv "$W/replay.elf" -DRV_CHECK=1 -DRV_SPEED $CFL | grep -v '^built'
{ printf 'none\nnone\n'; for f in $IGNORE; do printf -- '--ignore\n%s\n' "$f"; done; [ -z "$DUMP" ] || echo --dump
  echo --replay; for f in "$@"; do echo "$(cd "$(dirname "$f")" && pwd)/$(basename "$f")"; done; } > "$R/args.txt"
exec "$H/run.sh" "$W/replay.elf" "$R"
