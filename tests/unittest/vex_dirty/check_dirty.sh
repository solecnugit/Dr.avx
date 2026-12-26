#!/bin/bash
# Checks of dravx's dirty mode that the unit tier, which runs each test once
# with default options, cannot make. Exits 0 only when every check passes.
#   modes:    every dirty_* test prints what it prints natively under
#             -thread_private, -store_translations and -disable_traces.
#             Under -thread_private a dirty thread's block that a signal
#             relinks would link straight to the thread's unmarked blocks,
#             which dirty_relink catches.
#   episode limit: one episode past -rw_dirty_blocks turns the marks on once.
#   time limit: short episodes whose dispatch passes -rw_dirty_pct turn the
#             marks on once, with no episode near the block limit.
#   other thread: a second thread that never writes a ZMM register never
#             goes dirty.
#   ZMM16-31: a thread whose only nonzero upper half is in zmm17 never goes
#             dirty, and dirty_hi16 prints what it prints natively.
# Usage: check_dirty.sh <dravx> [dravx options]
d=$1
shift
dir=$(dirname "$0")
live='Times a ZMM0-15 upper half went live'
dirty='Times a thread went dirty while the marks were off'
fallbacks='Dirty-mode fallbacks to the marks'
longest='Longest dirty-mode episode (blocks)'
fail=0
stat() {
    printf '%s\n' "$1" | sed -n "s/^ *$2 : *\([0-9]*\)$/\1/p"
}
# same <name> <test and args> -- <dravx options>: dravx prints what native
# does, with the same status. A Debug build also prints its rewrite logs, so
# only the lines native prints are compared, in order; a wrong value drops
# its line and so still fails.
same() {
    local name=$1 t=$2 arg=$3
    shift 3
    local want got rc wrc
    want=$(cd "$dir" && timeout 300 "./$t" $arg 2>&1)
    wrc=$?
    got=$(cd "$dir" && timeout 300 "$d" -quiet "$@" -- "./$t" $arg 2>&1)
    rc=$?
    if [ $rc -eq $wrc ] &&
        [ "$want" = "$(printf '%s\n' "$got" | grep -Fx -f <(printf '%s\n' "$want"))" ]; then
        echo "$name: PASS"
    else
        echo "$name: FAIL (status $rc, native $wrc)"
        printf '%s\n' "$got" | tail -20 | sed 's/^/    /'
        fail=1
    fi
}
for t in dirty_ibl dirty_relink dirty_abort dirty_end dirty_fault dirty_two dirty_fallback dirty_flush dirty_hi16; do
    for o in -thread_private -store_translations -disable_traces; do
        same "$t $o" $t "" "$o" "$@"
    done
done
# stats <test arg> <dravx options>: run with release statistics on stderr.
stats() {
    local arg=$1
    shift
    (cd "$dir" && timeout 300 "$d" -quiet -rstats_to_stderr "$@" -- ./dirty_fallback $arg 2>&1 >/dev/null)
}
same "episode limit, values" dirty_fallback long -rw_dirty_blocks 1000 "$@"
err=$(stats long -rw_dirty_blocks 1000 "$@")
if [ "$(stat "$err" "$fallbacks")" = 1 ] && [ "$(stat "$err" "$live")" = 1 ] &&
    [ "$(stat "$err" "$longest")" = 1000 ]; then
    echo "episode limit: PASS"
else
    echo "episode limit: FAIL (fallbacks $(stat "$err" "$fallbacks"), longest $(stat "$err" "$longest"))"
    fail=1
fi
same "time limit, values" dirty_fallback short -rw_dirty_pct 0 "$@"
err=$(stats short -rw_dirty_pct 0 "$@")
n=$(stat "$err" "$longest")
if [ "$(stat "$err" "$fallbacks")" = 1 ] && [ "$(stat "$err" "$live")" = 1 ] && [ "${n:-0}" -lt 100 ]; then
    echo "time limit: PASS"
else
    echo "time limit: FAIL (fallbacks $(stat "$err" "$fallbacks"), longest $n)"
    fail=1
fi
err=$(cd "$dir" && timeout 300 "$d" -quiet -rstats_to_stderr "$@" -- ./dirty_two 2>&1 >/dev/null)
if [ "$(stat "$err" "$dirty")" = 1 ] && [ -z "$(stat "$err" "$fallbacks")" ]; then
    echo "other thread: PASS"
else
    echo "other thread: FAIL (dirty episodes $(stat "$err" "$dirty"), fallbacks $(stat "$err" "$fallbacks"))"
    fail=1
fi
err=$(cd "$dir" && timeout 300 "$d" -quiet -rstats_to_stderr "$@" -- ./dirty_hi16 2>&1 >/dev/null)
if printf '%s\n' "$err" | grep -q 'statistics:' && [ -z "$(stat "$err" "$dirty")" ] && [ -z "$(stat "$err" "$live")" ]; then
    echo "ZMM16-31: PASS"
else
    echo "ZMM16-31: FAIL (dirty episodes $(stat "$err" "$dirty"), marks turned on $(stat "$err" "$live"))"
    fail=1
fi
exit $fail
