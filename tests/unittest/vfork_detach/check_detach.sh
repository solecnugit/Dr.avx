#!/bin/bash
# Detaches with dr_app_stop_and_cleanup while a vfork child runs, which needs
# a program linked against libdynamorio.so, so the unit tier cannot run it.
# The vfork parent sleeps in the kernel until its child exits, where it cannot
# take detach's suspend signal; detach must wait for the child, not hang.
#   plain: no ZMM code.
#   zmm:   another thread does the first ZMM0-15 write while the child runs,
#          so dravx also wants its VEX upper-zero marks reset. Threads held
#          for that reset keep aborting trace recordings, which in a Debug
#          build also checks how a backed-off trace head is relinked.
#   late:  the ZMM write comes after detach began, so the threads held for
#          the reset retry it while detach waits for the vfork child; a reset
#          and a detach that suspend every thread at once deadlock.
# The threads race, so plain and zmm run 4 times and late 8 times.
# Usage: check_detach.sh <build dir or its bin64/dravx>, such as build-loop or
# build-loop-debug/bin64/dravx. Exits 0 only when every case passes.
if [ -f "$1" ]; then
    b=$(cd "$(dirname "$1")/.." && pwd)
else
    b=$(cd "$1" && pwd)
fi
lib=$(ls -d "$b"/lib64/release "$b"/lib64/debug 2>/dev/null | head -1)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
if ! gcc -O1 -pthread -DLINUX -DX86_64 -I"$b/include" -o "$tmp/vfork_detach" \
    "$(dirname "$0")/vfork_detach.c" -L"$lib" -ldynamorio -Wl,-rpath,"$lib"; then
    echo "build: FAIL"
    exit 1
fi
fail=0
for mode in plain zmm late; do
    res=PASS
    runs=4
    [ $mode = late ] && runs=8
    for run in $(seq $runs); do
        # A file, not a pipe: a vfork child left behind by a dead parent would
        # keep a pipe open.
        timeout -s KILL 60 "$tmp/vfork_detach" $mode > "$tmp/out" 2>&1
        rc=$?
        pkill -9 -f "^$tmp/vfork_detach" 2>/dev/null
        if [ $rc -eq 137 ]; then
            res="FAIL (run $run hung for 60 s)"
        elif [ $rc -ne 0 ]; then
            res="FAIL (run $run status $rc: $( (grep -e 'Internal Error' -e '^dravx:' \
                "$tmp/out"; grep -v '^\[DEBUG\]' "$tmp/out" | tail -n 2) | tr '\n' '|' |
                cut -c1-400))"
        fi
        [ "$res" = PASS ] || break
    done
    echo "$mode: $res"
    [ "$res" = PASS ] || fail=1
done
exit $fail
