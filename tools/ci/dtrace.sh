#!/bin/sh
# Checks Freesbee's DTrace probes on FreeBSD: runs the desktop preview under
# tools/perf/dtrace/startup.d and fails unless the startup probes fired.
# Needs root (DTrace). Usage: sh tools/ci/dtrace.sh <build dir>
set -u

build=${1:-build}
preview="$build/tools/desktop-preview/freesbee-desktop-preview"
out=$(mktemp)

if [ "$(uname)" != FreeBSD ]; then
    echo "skip dtrace: not FreeBSD"
    exit 0
fi
kldload -n dtraceall 2>/dev/null || true

QT_QPA_PLATFORM=offscreen timeout 120 \
    dtrace -qZs tools/perf/dtrace/startup.d \
    -c "$preview --measure $out.json" > "$out" 2>&1
status=$?
cat "$out"

missing=""
for phase in engine window first-frame; do
    grep -q "freesbee-desktop-preview *$phase\$" "$out" || missing="$missing $phase"
done
rm -f "$out" "$out.json"

if [ $status -ne 0 ] || [ -n "$missing" ]; then
    echo "FAIL dtrace: status $status, probes that did not fire:${missing:- none}"
    exit 1
fi
echo "ok   dtrace probes"
