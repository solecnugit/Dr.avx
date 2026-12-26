#!/bin/bash
# usage: edge.sh <bin64/dravx> [extra DR options]
# Pins a 16M vmcode at 0x500000000000 and fills it with blocks that all read
# a target just below it, so DR reserves code memory beyond vmcode while one
# of them is being built. Each reservation must stay within the target's
# reach, which with the space below vmcode taken is at its window's top.
# With no room left within reach, DR must reset and stay in vmcode, or
# without resets stop with a message, never reserve out of reach.
cd "$(dirname "$0")"
D=$1; shift
export RIP_REACH_VMCODE=0x500000000000-0x500001000000
run() {
    "$D" -quiet -no_vm_base_near_app -vm_base 0x500000000000 -vm_max_offset 0x0 \
        -vm_size 16M -vmheap_size 256M "$@" -- ./rip_reach edge $mode
}
err=$(mktemp)
trap 'rm -f "$err"' EXIT
fail() { echo "$1: rc=$rc"; echo "$out" | head -5; grep -v "^<\(Initial\|Paste\|set conf\|add-sym\)" "$err" | head -5; exit 1; }
mode= out=$(run "$@" 2>"$err" | tail -n 1; exit ${PIPESTATUS[0]}); rc=$?
[ $rc -eq 0 ] && [ "$out" = ok ] || fail "edge"
mode=full out=$(run "$@" 2>"$err" | tail -n 1; exit ${PIPESTATUS[0]}); rc=$?
[ $rc -eq 0 ] && [ "$out" = "ok (nothing reserved beyond vmcode)" ] || fail "edge full"
mode=full out=$(run "$@" -no_enable_reset 2>"$err" | tail -n 1; exit ${PIPESTATUS[0]}); rc=$?
[ $rc -ne 0 ] && grep -q "No reachable memory left within reach" "$err" || fail "edge full -no_enable_reset"
echo PASS
