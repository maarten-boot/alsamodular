#!/bin/bash
# T69 driver. run1.sh <ams> <patch> <log> [extra ams args]: start ams, play notes.mid into it, stop
ams=$1; patch=$2; log=$3; shift 3
d=$(dirname "$0")
HOME=$d/home QT_QPA_PLATFORM=offscreen UBSAN_OPTIONS=print_stacktrace=1 \
  timeout -k 4 14 "$ams" -v --no-autoconnect "$@" "$patch" > "$log" 2>&1 &
pid=$!
port=
for i in $(seq 1 40); do
  port=$(aconnect -o 2>/dev/null | awk -F"'" '/^client [0-9]+: .ams_[0-9]+ Midi/ {split($1,a," "); c=a[2]; sub(":","",c)} c && /ams in/ {print c":0"; exit}')
  [ -n "$port" ] && break
  sleep 0.25
done
if [ -n "$port" ]; then
  sleep 1
  aplaymidi -p "$port" "$d/notes.mid" >> "$log.play" 2>&1; echo "aplaymidi rc=$? port=$port" >> "$log.play"
else
  echo "no ams port" >> "$log.play"
fi
sleep 1
kill -TERM $pid 2>/dev/null
wait $pid; echo "rc=$?" >> "$log.play"
