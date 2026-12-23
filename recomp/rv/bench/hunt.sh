#!/bin/bash
# hunt.sh MAX EVERY: the first frame that differs, then the function and the stretch of code whose translation does it
H=$(cd "$(dirname "$0")" && pwd); W=${WORK:-$(cd "$H/../../.." && pwd)/build/rv-bench}
F=$(T=${T:-200} "$H/cmp.sh" $1 $2 | grep FIRST | grep -oE '[0-9]+ *$' | tr -d ' '); [ -z "$F" ] && { echo "all $1 frames the same"; exit; }
echo "frame $F"; R=$(python3 "$H/culprit.py" $F | tail -1); echo "$R"
set -- $(echo "$R" | grep -oE '[0-9A-F]{8}'); [ -n "$2" ] && python3 "$H/culprit.py" $F function $1 $2 | tail -1
