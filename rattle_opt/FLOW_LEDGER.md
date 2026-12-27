# Flow Ledger: `appleseedhq/appleseed` (`foundation::CompressedUnitVector`)

## Step 1: Upstream Rules, Frozen Oracle & Shipped Baseline

- **Upstream commit:** `c4ba828` (`upstream/master`)
- **License:** MIT (repo root `LICENSE.txt` and all target/included headers). Permissive -> `rattle-opt` may be sanitized and pushed to fork.
- **AI policy:** None stated in repo (`CONTRIBUTING.md`, `AGENTS.md`, `CLAUDE.md` absent; `docs/source/contributing/contributing.rst` has no AI restriction). No issue-first rule or DCO/CLA requirement.
- **Base branch & template:** `master`; no `.github/PULL_REQUEST_TEMPLATE.md`.
- **Overlapping PRs:** None touching `compressedunitvector.h` or `test_compressedunitvector.cpp`.
- **Real upstream unit test baseline:** Compiled and ran `src/appleseed/foundation/meta/tests/test_compressedunitvector.cpp` with appleseed's `foundation/utility/test/` runner (`g++ -O3 -fgcse-las -fgcse-sm -fno-math-errno -msse2 -DNDEBUG -DAPPLESEED_USE_SSE -std=c++17`):
  - `Ran 1 test cases: passed=1 failed=0 assertions=2048`
- **Frozen golden oracle (unmodified upstream, `-ffp-contract=off`, `N = 262,177` = 33 edge vectors + 262,144 uniform sphere vectors; plus 131,072 exhaustive `int16_t` decode pairs):**
  - Independent `double` reference: `min_cos_f64 = 0.999999991902`, `max(1 - cos) = 8.098e-9`.
  - `oracle_enc.bin` SHA-256: `788541fb44468d348f22e1e6dadd5057c8b6b6750ddb6aa2ae4ca38dadccdd04`
  - `oracle_dec.bin` SHA-256: `b4c53ff50f94c75013c91084fdcd4b07340b09eb6471696c1dd72bd95aeb2868`
  - `oracle_dec_edge.bin` SHA-256: `8ecb733a9b0db25580e3063032ac97a27f341afe1d3b41ef06c31debd70a9070`
- **Baseline `-fstack-usage` (`g++ 16.2.1 -O3 -msse2 -DNDEBUG -DAPPLESEED_USE_SSE`):**
  - `CompressedUnitVector(const Vector3f&)`: `8 B` static
  - `operator Vector3f() const`: `8 B` static
- **Initial probe measurements (AMD Ryzen 9 7900X3D, x86-64 Linux, pinned `taskset -c 0`, `CLOCK_THREAD_CPUTIME_ID`, 20 rounds after 5 warmup, `N = 262,144` uniform sphere vectors):**
  - GCC 16.2.1 Ship (`-O3 -fgcse-las -fgcse-sm -fno-math-errno -msse2 -DNDEBUG -DAPPLESEED_USE_SSE`):
    - Encode: `42.38 ns/v` -> `18.83 ns/v` (**2.25x**, 0 diffs)
    - Decode (batch): `9.57 ns/v` -> `2.01 ns/v` (**4.75x**, 0 diffs)
    - Decode (dependent latency): `20.25 ns/v` -> `16.72 ns/v` (**1.21x**, 0 diffs)
  - Clang 23.1.5 Ship (`-O3 -fno-math-errno -msse2 -DNDEBUG -DAPPLESEED_USE_SSE`):
    - Encode: `30.78 ns/v` -> `18.11 ns/v` (**1.70x**, 0 diffs)
    - Decode (batch): `9.76 ns/v` -> `6.34 ns/v` (**1.54x**, 0 diffs)
  - GCC 16.2.1 AVX2 (`-mavx2 -mfma -ffp-contract=off -DAPPLESEED_USE_AVX2`):
    - Encode: `33.86 ns/v` -> `18.12 ns/v` (**1.87x**, 0 diffs)
    - Decode (batch): `8.63 ns/v` -> `1.00 ns/v` (**8.62x**, 0 diffs)
    - Decode (dependent latency): `19.54 ns/v` -> `16.20 ns/v` (**1.21x**, 0 diffs)

## Step 2 & Step 3: Portable Rattle Proofs (`//base`, `//opt`, `//:appleseed_bridge`)

- Pending.

## Resumed verification on 2026-12-27

The earlier target sheet describes intended coverage. The proof and publication gates are still open. The native candidate was the existing OptCUV4 probe in build_probe/bench_v4.cpp, separate from the upstream header. No correctness fix was substantiated.

- On x86-64 Linux, AMD Ryzen 9 7900X3D, GCC 16.2.1, -std=c++17 -O3 -fgcse-las -fgcse-sm -fno-math-errno -msse2 -DNDEBUG -DAPPLESEED_USE_SSE, the upstream focused suite passed one case with 2,048 assertions. Ship CMake configuration stopped at CMakeLists.txt:260 because Boost >= 1.86 was unavailable.
- The unmodified oracle reproduced all three hashes above. The SSE2 candidate with -ffp-contract=off matched the three files byte for byte, including 262,177 vectors and 131,072 diagonal/anti-diagonal pairs. Worst double-precision cosine deficit was 8.098e-9. Replacing the final strict comparison with >= failed at encoded byte 1. The ASan/UBSan probe passed at -O1.
- CPU 0, 262,144 uniform sphere samples, five warmups then 20 measured rounds per run, upper median thread CPU time in ns/vector. Upstream to SSE2 encode 41.89 to 18.43 and 41.56 to 18.40. Batch decode 9.31 to 2.01 and 9.34 to 2.01. Dependent decode 19.68 to 16.41 and 20.21 to 16.64. Scalar encode 41.38 and 39.81. No differences in either run. These are C++ probe timings only.
- Fixed the conversion import, canonicalized the raw Z and reciprocal via idempotence, and propagated winner tag equality through the sequential argmax. The first proof run exposed missing SIMD lane and scatter proofs. No contract changes. The duplicate scan reported no matches.
- The final bazel test --jobs=2 --disk_cache="$HOME/.cache/rattle-bazel-disk-cache" --nocache_test_results @rattle_dsp_proofs//dsp_core:dsp_core_test //base:appleseed_base_test //opt:appleseed_opt_test passed dsp_core only. The conversion, tag equality, explicit squared norm terms, and original Argmax4 type diagnostics cleared. The checker still cannot establish tests-test_oct_roundtrip_axes-assert_eq!abort-else-bits-eq-allowed at base/src/lib.rt:234. Open SIMD goals include oct_decode_f32x8_core-returns-clause-rx, dec_scatter-preserved, oct_eval4_f32x4-returns-clause-c0, oct_argmax4_tree_rt-returns and oct_encode_one_opt-returns-clause-rx. The optimized test also needs loop invariants. No FFI or proof mutation verdict, no publication. Bazel shut down.
