"""Generate mixed SIMD sequences, or compare them using the supplied dravx."""

import random
import subprocess
import sys
import tempfile
from pathlib import Path


def generate():
    rng = random.Random(723592)
    code = ['.text', '.globl mixed', 'mixed:']
    for _ in range(256):
        code += ['call .Linit', 'mov $0x7fffffff,%eax', 'add $1,%eax']
        for j in range(30):
            d, s, x = rng.randrange(16), rng.randrange(16), rng.randrange(32)
            m = 64 * rng.randrange(32)
            choices = [
                f'vmovdqu {m}(%rdi),%xmm{d}',
                f'vmovdqu {m}(%rdi),%ymm{d}',
                f'movdqu {m}(%rdi),%xmm{d}',
                f'vpxor %ymm{d},%ymm{s},%ymm{d}',
                f'vpshufd $0x27,%xmm{s},%xmm{d}',
                f'vmovdqu64 %zmm{d},%zmm{x}',
                f'vmovdqu64 {m}(%rdi),%zmm{d}',
                f'vmovdqu64 {m}(%rdi),%zmm{d}{{%k1}}',
                f'vmovdqu64 %zmm{x},%zmm{d}{{%k1}}',
                f'vpxor %xmm{d},%xmm{d},%xmm{d}',
                f'vaddps %ymm{d},%ymm{d},%ymm{s}',
            ]
            if j < 15:
                choices += ['vzeroall', 'vzeroupper']
            op = rng.choice(choices)
            if '%k1' in op:
                code += [f'mov ${rng.randrange(256)},%edx', 'kmovw %edx,%k1']
            code.append(op)
        code.append('call .Lsave')
    code += ['ret', '.Linit:']
    code += [f'vmovdqu64 {64*i}(%rdi),%zmm{i}' for i in range(32)]
    code += ['ret', '.Lsave:']
    code += [f'vmovdqu64 %zmm{i},{64*i}(%rsi)' for i in range(32)]
    code += ['lahf', 'seto %al', 'mov %rax,2048(%rsi)', 'add $2056,%rsi', 'ret',
             '.section .note.GNU-stack,"",@progbits']
    return '\n'.join(code) + '\n'


def compare(dravx):
    with tempfile.TemporaryDirectory() as tmp:
        exe = Path(tmp) / 'mixed'
        for pie in ('-pie', '-no-pie'):
            subprocess.run(['gcc', pie, Path(__file__).with_suffix('.c'), '-x',
                            'assembler', '-', '-o', exe], input=generate(), text=True, check=True)
            expected = subprocess.check_output([exe]).splitlines()
            for flags in ([], ['-disable_traces'], ['-thread_private']):
                actual = subprocess.check_output([dravx, '-quiet', '-rw_verify', '1',
                                                  *flags, '--', exe]).splitlines()
                if len(actual) != len(expected):
                    sys.exit(f'{pie} {flags}: expected {len(expected)} lines, got {len(actual)}')
                bad = [i for i, row in enumerate(actual) if row != expected[i]]
                print(pie, flags, len(actual), 'sequences, differing:', len(bad), bad[:10])
                if bad:
                    sys.exit(1)


if __name__ == '__main__':
    if len(sys.argv) == 1:
        sys.stdout.write(generate())
    else:
        for dravx in sys.argv[1:]:
            compare(dravx)
