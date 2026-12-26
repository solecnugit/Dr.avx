#!/bin/bash
# Debug-build checks of when dravx gives blocks its VEX upper-zero marks,
# which the unit tier cannot see. Exits 0 only when every check passes.
#   zero:     xsavec/xrstor round trips that load only zero ZMM upper halves,
#             as ld.so's lazy-binding resolver does at the first PLT call of
#             every program, leave every thread clean and the marks off.
#   nonzero:  one round trip that loads a nonzero upper half makes the
#             thread dirty, so it runs marked blocks of its own, and leaves
#             the marks off for the process.
#   fallback: with -rw_dirty_blocks 1 the first dirty block turns the marks
#             on for the process through a cache reset.
#   lost reset: every case still passes when the first resets abort.
#   linked window: another thread that reaches the first ZMM block through
#             a link still reads a zero upper half after a VEX write, in
#             dirty mode and while aborting resets keep the marks off.
#   resets never succeed: dravx stops with its message and a nonzero status
#             instead of holding every thread forever.
# Usage: check_flag.sh <Debug dravx> [dravx options]
# Needs a Debug build: -rw_fail_resets is an internal option. Under
# -no_enable_reset the marks are always on, so "nonzero" reports FAIL there.
d=$1
shift
elf=$(dirname "$0")/vex_mark_reset_avx512
live='Times a ZMM0-15 upper half went live'
dirty='Times a thread went dirty while the marks were off'
fail=0
stat() {
    printf '%s\n' "$1" | sed -n "s/^ *$2 : *\([0-9]*\)$/\1/p"
}
for mode in zero nonzero fallback; do
    arg=$mode
    opts=
    if [ $mode = fallback ]; then
        arg=nonzero
        opts=-rw_dirty_blocks\ 1
    fi
    err=$(timeout 300 "$d" -quiet -rstats_to_stderr $opts "$@" -- "$elf" $arg 2>&1 >/dev/null)
    rc=$?
    nlive=$(stat "$err" "$live")
    ndirty=$(stat "$err" "$dirty")
    if ! printf '%s\n' "$err" | grep -q 'statistics:'; then
        echo "$mode: FAIL (no statistics)"
        fail=1
    elif [ $rc -ne 0 ]; then
        echo "$mode: FAIL (status $rc)"
        fail=1
    elif [ $mode = zero ] && [ -n "$nlive$ndirty" ]; then
        echo "$mode: FAIL (marks turned on ${nlive:-0} times, ${ndirty:-0} dirty episodes)"
        fail=1
    elif [ $mode = nonzero ] && { [ -z "$ndirty" ] || [ -n "$nlive" ]; }; then
        echo "$mode: FAIL (${ndirty:-0} dirty episodes, marks turned on ${nlive:-0} times)"
        fail=1
    elif [ $mode = fallback ] && [ "$nlive" != 1 ]; then
        echo "$mode: FAIL (marks turned on ${nlive:-0} times)"
        fail=1
    else
        echo "$mode: PASS"
    fi
done
run() {
    local name=$1
    shift
    timeout 300 "$d" -quiet "$@" >/dev/null 2>&1
    local rc=$?
    if [ $rc -eq 0 ]; then
        echo "$name: PASS"
    else
        echo "$name: FAIL (status $rc)"
        fail=1
    fi
}
run "lost reset" -rw_dirty_blocks 1 -rw_fail_resets 2 "$@" -- "$elf"
run "linked window" "$@" -- "$elf" linked
run "linked window, -disable_traces" -disable_traces "$@" -- "$elf" linked
run "linked window, aborting resets" -rw_dirty_blocks 1 -rw_fail_resets 200000 "$@" -- "$elf" linked
run "linked window, aborting resets, -disable_traces" -rw_dirty_blocks 1 -rw_fail_resets 200000 -disable_traces "$@" -- "$elf" linked
err=$(timeout 300 "$d" -quiet -rw_dirty_blocks 1 -rw_fail_resets 100000000 "$@" -- "$elf" nonzero 2>&1 >/dev/null)
rc=$?
if [ $rc -ne 0 ] && printf '%s\n' "$err" | grep -q '^dravx: cannot turn on VEX upper-zero marks'; then
    echo "resets never succeed: PASS"
else
    echo "resets never succeed: FAIL (status $rc, no dravx message)"
    fail=1
fi
exit $fail
