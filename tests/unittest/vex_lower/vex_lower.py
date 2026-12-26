#!/usr/bin/env python3
"""Emit the cases of vex_lower_avx512: unmasked narrow EVEX forms that use
XMM16-31 or YMM16-31 in every operand slot. Each case loads all 32 ZMM
registers, runs one instruction, reads its destination as a ZMM in the same
block, and stores every register, the flags and the memory operand. The C
side hashes the result; native execution is the reference."""
import random
import re

SCALAR = ['vaddsd', 'vsubsd', 'vmulsd', 'vdivsd', 'vminsd', 'vmaxsd', 'vsqrtsd', 'vcvtsd2ss',
          'vaddss', 'vsubss', 'vmulss', 'vdivss', 'vminss', 'vmaxss', 'vsqrtss', 'vcvtss2sd']
FMA = ['v%s%s%s' % (k, o, t) for k in ('fmadd', 'fmsub', 'fnmadd', 'fnmsub')
       for o in ('132', '213', '231') for t in ('sd', 'ss')]
PACKED = ['vaddpd', 'vsubps', 'vmulpd', 'vdivps', 'vminpd', 'vmaxps', 'vandpd', 'vandnps',
          'vorpd', 'vxorps', 'vunpcklpd', 'vunpckhps', 'vfmadd231pd', 'vfmsubadd132ps']
COMPARE = ['vcomisd', 'vcomiss', 'vucomisd', 'vucomiss']

# (operands, destination register or None); %m is the memory operand.
SCALAR_FORMS = [
    ('%xmm21, %xmm5, %xmm1', 1),     # high source in r/m
    ('%xmm13, %xmm20, %xmm11', 11),  # high source in vvvv
    ('%xmm2, %xmm1, %xmm16', 16),    # high destination
    ('%xmm17, %xmm18, %xmm19', 19),
    ('%xmm4, %xmm16, %xmm16', 16),
    ('%xmm16, %xmm4, %xmm16', 16),
    ('%xmm16, %xmm16, %xmm1', 1),
    ('%m, %xmm20, %xmm26', 26),
    ('%m, %xmm2, %xmm3', 3),
    ('%xmm20, %xmm10, %xmm11', 11),  # operands in the scratch registers
    ('%xmm10, %xmm21, %xmm12', 12),
]
FMA_FORMS = [
    ('%xmm17, %xmm18, %xmm19', 19),
    ('%xmm21, %xmm5, %xmm1', 1),
    ('%xmm5, %xmm20, %xmm1', 1),
    ('%xmm2, %xmm3, %xmm16', 16),
    ('%m, %xmm20, %xmm26', 26),
    ('%xmm16, %xmm16, %xmm16', 16),
    ('%xmm10, %xmm20, %xmm11', 11),
]
PACKED_FORMS = [
    ('%{w}21, %{w}5, %{w}1', 1),
    ('%{w}13, %{w}20, %{w}11', 11),
    ('%{w}2, %{w}1, %{w}16', 16),
    ('%{w}17, %{w}18, %{w}19', 19),
    ('%m, %{w}20, %{w}26', 26),
]
COMPARE_FORMS = [('%xmm21, %xmm5', None), ('%xmm5, %xmm21', None),
                 ('%xmm20, %xmm21', None), ('%m, %xmm20', None)]
MOVES = [
    ('vmovsd %m, %xmm23', 23), ('vmovsd %xmm21, %m', None), ('vmovsd %xmm21, %xmm5, %xmm1', 1),
    ('vmovsd %xmm5, %xmm21, %xmm22', 22), ('vmovsd %xmm20, %xmm21, %xmm1', 1),
    ('{evex} vmovsd %m, %xmm3', 3),
    ('vmovss %m, %xmm23', 23), ('vmovss %xmm21, %m', None), ('vmovss %xmm21, %xmm5, %xmm1', 1),
    ('vmovss %xmm5, %xmm21, %xmm22', 22),
    ('vmovapd %xmm21, %xmm1', 1), ('vmovapd %xmm1, %xmm21', 21), ('vmovapd %ymm21, %ymm22', 22),
    ('vmovapd %m, %ymm20', 20), ('vmovapd %ymm20, %m', None), ('vmovaps %xmm21, %m', None),
    ('vmovups %m, %xmm24', 24), ('vmovupd %ymm24, %ymm3', 3), ('vmovups %ymm3, %ymm24', 24),
    ('{evex} vmovaps %xmm2, %xmm3', 3),
]


# Short runs of lowered, VEX, legacy SSE and integer instructions on high
# registers and the low ones the lowering borrows, so the rewriter keeps
# scratch registers borrowed and copies of the TLS slots in them across
# instructions. Legacy SSE writes keep bits 255:128.
HIGH = [16, 17, 20, 24, 25]
LOW = [0, 1, 2, 10, 11, 12]


def sequence(rng):
    def r(pool):
        return '%%xmm%d' % rng.choice(pool)
    both = HIGH + LOW
    seq = []
    for _ in range(6):
        k = rng.randrange(10)
        op = rng.choice(['vaddsd', 'vmulsd', 'vsubsd', 'vminsd', 'vfmadd231sd'])
        if k < 4:
            seq.append('%s %s, %s, %s' % (op, r(both), r(both), r(HIGH)))
        elif k == 4:
            seq.append('%s %s, %s, %s' % (op, r(HIGH), r(HIGH), r(LOW)))
        elif k == 5:
            seq.append('%s %%m, %s, %s' % (op, r(both), r(both)))
        elif k == 6:
            seq.append('%s %s, %s, %s' % (op, r(LOW), r(LOW), r(LOW)))
        elif k == 7:
            seq.append('%s %s, %s' % (rng.choice(['addsd', 'mulsd', 'movsd']), r(LOW), r(LOW)))
        elif k == 8:
            a, b, c = (rng.choice(both) for _ in range(3))
            seq.append('vaddpd %%ymm%d, %%ymm%d, %%ymm%d' % (a, b, c))
        else:
            seq.append(rng.choice(['lea 8(%r8), %r9', 'vmovapd %s, %s' % (r(both), r(both))]))
    if not any(re.search(r'mm(1[6-9]|2[0-9]|3[01])', i) for i in seq):
        seq[0] = 'vaddsd %xmm16, %xmm17, %xmm20'
    return '; '.join(seq)


def cases():
    for op in SCALAR:
        for ops, d in SCALAR_FORMS:
            yield '%s %s' % (op, ops), d
    for op in FMA:
        for ops, d in FMA_FORMS:
            yield '%s %s' % (op, ops), d
    for op in PACKED:
        for w in ('xmm', 'ymm'):
            for ops, d in PACKED_FORMS:
                yield '%s %s' % (op, ops.format(w=w)), d
    for op in COMPARE:
        for ops, d in COMPARE_FORMS:
            yield '%s %s' % (op, ops), d
    yield from MOVES
    rng = random.Random(512)
    for _ in range(400):
        yield sequence(rng), None


def main():
    out = ['.text']
    names = []
    for n, (insn, dst) in enumerate(cases()):
        insn = insn.replace('%m', '64(%rdx)')
        # Without a high register the assembler would pick VEX.
        if not re.search(r'mm(1[6-9]|2[0-9]|3[01])', insn) and not insn.startswith('{evex}'):
            insn = '{evex} ' + insn
        for split in (0, 1) if ';' not in insn else (0,):
            name = 'vl_%d_%d' % (n, split)
            names.append((name, insn, split))
            out += ['.globl %s' % name, '.type %s, @function' % name, '%s:' % name,
                    '    call vl_load']
            if split:
                # VEX writes leave markers that the EVEX form must keep or replace.
                out += ['    vmovaps %xmm1, %xmm1', '    vmovaps %xmm5, %xmm5']
            out.append('    ' + insn)
            if split:
                out += ['    jmp 1f', '1:']
            if dst is not None:
                out.append('    vmovdqu64 %%zmm%d, 2048+64(%%rsi)' % dst)
            out += ['    jmp vl_store']
    out += ['.globl vl_load', 'vl_load:']
    out += ['    vmovdqu64 %d(%%rdi), %%zmm%d' % (64 * i, i) for i in range(32)]
    out += ['    ret', '.globl vl_store', 'vl_store:', '    pushfq', '    popq 2048(%rsi)']
    out += ['    vmovdqu64 %%zmm%d, %d(%%rsi)' % (i, 64 * i) for i in range(32)]
    out += ['    vstmxcsr 2056(%rsi)', '    ret']
    out += ['.section .rodata', '.globl vl_cases', '.balign 8', 'vl_cases:']
    out += ['    .quad %s, .Ln_%s' % (name, name) for name, _, _ in names]
    out += ['    .quad 0, 0']
    for name, insn, split in names:
        out += ['.Ln_%s: .asciz "%s%s"' % (name, insn.replace('"', ''), ' /split' if split else '')]
    print('\n'.join(out))


main()
