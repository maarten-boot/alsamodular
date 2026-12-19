#!/bin/bash
# Run ams under gdb; on a crash write all thread backtraces to a log (F37).
# Usage (from repo root): ./tmp/ams-gdb.sh <path-to-ams> [ams options] [patch.ams]
# Build ams with -g (e.g. CXXFLAGS="-O1 -g") for file:line in the backtrace.
# pw-jack: ams re-executes itself under pw-jack when no JACK server runs,
# which would leave gdb attached to the wrong process.
set -u
ams=${1:?usage: $0 <path-to-ams> [ams options]}; shift
log="$(dirname "$0")/ams-crash-$(date +%Y%m%d-%H%M%S).log"
runner=()
command -v pw-jack >/dev/null && runner=(pw-jack)
"${runner[@]}" gdb -q -batch \
  -ex 'set pagination off' \
  -ex 'handle SIGPIPE nostop noprint pass' \
  -ex run \
  -ex 'echo \n=== crash backtrace ===\n' \
  -ex bt \
  -ex 'thread apply all bt' \
  --args "$ams" "$@" 2>&1 | tee "$log"
if grep -q '=== crash backtrace ===' "$log" && grep -q 'received signal' "$log"; then
  echo "Crash log: $log"
else
  rm -f "$log"   # normal exit: nothing to keep
fi
