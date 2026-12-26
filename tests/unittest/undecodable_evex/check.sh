#!/bin/sh
# check.sh <bin64/dravx>: an EVEX instruction DR cannot decode must stop the
# program with dravx's "unimplemented" line, not a forged SIGILL. The probe is
# built in a temporary directory so the unit tier, which runs every ELF in the
# tree against native, does not pick up a case that fails by design.
set -u
dravx=${1:?usage: check.sh <bin64/dravx>}
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT
cc -O0 -mavx512f -o "$dir/probe" "$(dirname "$0")/undecodable_evex.c" || exit 1
out=$("$dir/probe")
case "$out" in PASS|SIGILL) ;; *) echo "native run printed: $out"; exit 1 ;; esac
"$dravx" -quiet -- "$dir/probe" > "$dir/stdout" 2> "$dir/stderr"
rc=$?
if [ $rc -eq 1 ] && grep -q '^dravx: unimplemented vEVEX\.MAP5\.58 at ' "$dir/stderr"; then
    echo PASS
    exit 0
fi
echo "dravx rc=$rc"
cat "$dir/stdout" "$dir/stderr"
exit 1
