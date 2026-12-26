# Dr.avx

[![License](https://img.shields.io/badge/License-BSD_3--Clause-blue.svg)](License.txt)
[![Platform](https://img.shields.io/badge/platform-Linux%20x86--64-lightgrey.svg)]()

> **Run AVX‑512 binaries on processors without native AVX‑512 support — transparently and efficiently.**

Dr.avx is an open‑source dynamic binary translator built on [DynamoRIO](https://dynamorio.org/) 10.0.0. It rewrites AVX‑512 instructions at runtime into equivalent sequences, so unmodified AVX‑512 binaries run on x86‑64 CPUs without AVX‑512. This addresses **Generational ISA Fragmentation (GIF)**: newer CPU generations dropping instructions that earlier ones supported.

## Build

Requires Linux x86‑64 (tested on Ubuntu 20.04, kernel 5.4), GCC 9.4+, and CMake 3.16+.

```bash
sudo apt-get install -y build-essential cmake git \
    libunwind-dev libsnappy-dev liblz4-dev libxxhash-dev

git clone https://github.com/solecnugit/Dr.avx.git
cd Dr.avx
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j"$(nproc)"
```

For a Debug build, configure with `-DCMAKE_BUILD_TYPE=Debug -DDEBUG=ON -DDR_FAST_IR=ON`. It prints the rewritten sequence for each AVX‑512 instruction and runs noticeably slower (3–5× on workloads such as GCC or Perl).

## Usage

```bash
./build/bin64/dravx -- <program> [args...]

# Example: a unit test with AVX-512 instructions
./build/bin64/dravx -- ./tests/unittest/vinteger/vinteger_avx512
```

Everything after `--` goes to the target program. On a CPU with AVX‑512, run the binary natively too to cross‑check results.

A Debug build prints each rewrite, for example:

```
[REWRITE INFO]: ==== Rewriting vpaddd at 0x0000000000000000 ====
vpaddd {%k0} %zmm0 %zmm1 -> %zmm0
[DEBUG]: ==== INSTRUCTION SEQUENCE ====
vmovdqu %ymm10 -> %gs:0x00000300[32byte]
vmovdqu %ymm11 -> %gs:0x00000340[32byte]
vmovdqu %gs:0xa0[32byte] -> %ymm10
vmovdqu %gs:0xe0[32byte] -> %ymm11
vpaddd %ymm0 %ymm1 -> %ymm0
vpaddd %ymm10 %ymm11 -> %ymm10
vmovdqu %ymm0 -> %gs:0x80[32byte]
vmovdqu %ymm10 -> %gs:0xa0[32byte]
vmovdqu %gs:0x00000300[32byte] -> %ymm10
vmovdqu %gs:0x00000340[32byte] -> %ymm11
```

## Tests

`tests/unittest/` has one directory per rewriter test, covering instruction families (e.g., `vshift`, `vpternlog`, `vpgatherdq`) and runtime cases such as signals, faults, and trace building. `tests/imported/unittest/` adds imported per‑instruction tests. Most directories include a prebuilt `*_avx512` binary and a `Makefile`:

```bash
make -C tests/unittest/vshift    # needs a GCC that accepts -mavx512f
./build/bin64/dravx -- ./tests/unittest/vshift/vshift_avx512
```

## Benchmark

`llama.cpp` token generation, single thread (`llama-bench -m llama2_xs_460m_experimental.q8_0.gguf -p 0 -n 64 -t 1 -b 512 -ngl 0 -r 5`):

| Runtime    | Tokens/s (↑)  |
|------------|--------------:|
| Native     | 25.11 ± 0.03  |
| Dr.avx     | 24.92 ± 0.11  |
| Intel SDE  |  9.78 ± 0.00  |

## Limitations

- Some AVX‑512 subsets and instructions are only partly implemented; see [coverage.md](docs/coverage.md).
- Workloads with heavy floating‑point hot paths may still trail native performance.

## Contributing

Contributions are welcome, especially broader AVX‑512 coverage, faster floating‑point paths, and more real‑world validation. Please open an issue before large changes, format with `clang-format`, and add unit tests for new translations. To add a new instruction, follow [guide.md](docs/guide.md).

## License

BSD 3‑Clause. See [License.txt](License.txt).
