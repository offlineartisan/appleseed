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

- **Proved crates (`#![targets("x86_64-linux")]`, `#![total]`, `proved = True`, 0 axioms, 0 `unsafe` blocks, 0 `dsp_core` duplicates):**
  - `//base:appleseed_base` (`oct_decode_one`, `oct_cand_err_scalar`, `oct_argmax4_seq_rt`, `oct_encode_one_base`, `oct_decode_batch_base`, `oct_encode_batch_base`)
  - `//opt:appleseed_opt` (`oct_decode_f32x8_core`, `oct_decode_batch_opt`, `oct_eval4_f32x4`, `oct_argmax4_tree_rt`, `oct_encode_one_opt`, `oct_encode_batch_opt`)
  - `//:appleseed_bridge` + `//:libappleseed_rattle.so` (`appleseed_oct_encode_base`, `appleseed_oct_encode_opt`, `appleseed_oct_decode_base`, `appleseed_oct_decode_opt`)
- **Key theorem (`opt/proofs/Argmax4.antt`):** 0-axiom IEEE-754 proof (`oct_argmax4_tree_eq_seq`) that the branchless 4-lane pairwise tree reduction (`oct_argmax4_tree`) agrees identically with the sequential strict-`>` loop (`oct_argmax4_seq`) for every 4-tuple of IEEE-754 binary32 floats (finite, ±0, ±inf, NaN, ties).
- **Bazel verification:** `bazel test --jobs=2 --nocache_test_results @rattle_dsp_proofs//dsp_core:dsp_core_test //base:... //opt:...` — 3/3 PASSED; `bazel build --jobs=2 //:appleseed_bridge //:libappleseed_rattle.so` — succeeded; `dup_scan.py --min 2 --extra rattle_opt` — 0 duplicates of `dsp_core`.
- **Proof planted-bug rejection (7/7 REFUSED):**
  - `base` encode, `base` decode, `opt` encode-tie, `opt` encode-tag, `opt` eval-fold, `opt` decode-scatter, `opt` decode-bound — all 7 refused by checker; clean restore rebuilt with rc=0.
- **Direct FFI parity (topic HEAD `e894fe2` vs `libappleseed_rattle.so`):**
  - `FFI Parity (N=262177 + 131072 edge decode): enc_rb=0 enc_ro=0 dec_rb=0 dec_ro=0 edge_rb=0 edge_ro=0`

## Step 4: Native Backport (`perf/compressedunitvector-sse2-branchless` @ `e894fe2c170b88d6614c0818d54f24b0c70f21bf`)

- **Files changed on topic branch (0 Rattle leakage):**
  - `src/appleseed/foundation/math/compressedunitvector.h` (+83/-14)
  - `src/appleseed/foundation/meta/tests/test_compressedunitvector.cpp` (+279/-0)
- **Full Ship build & unit test suite (GCC 16.2.1, Boost 1.87, OIIO 2.5.18, OSL 1.13.12):**
  - `sandbox/bin/Ship/appleseed.cli --run-unit-tests --verbose-unit-tests`: **193 suites, 1,577 cases, 415,409 assertions, 0 failed** (including all 4 cases in `Foundation_Math_CompressedUnitVector`).
- **Multi-compiler, sanitizer & cross-arch test suite (`test_compressedunitvector.cpp`, 26,803 assertions):**
  - Passed on GCC 16.2.1 Debug (`-O0 -g -Wall -Werror`), GCC Ship SSE2, Clang 23.1.5 Ship SSE2 (`-Wno-deprecated-literal-operator` for pre-existing `internedstring.h:98`), GCC AVX2 (`-ffp-contract=off`), GCC Scalar (`-DUSE_SSE=OFF`), GCC ASan+UBSan, Clang ASan+UBSan, and ARM64 (`zig c++ -target aarch64-linux-musl` + `qemu-aarch64-static`, both default FP contraction and `-ffp-contract=off`).
- **Native planted-bug check against appleseed's own unit test suite (14/14 CAUGHT):**
  - `tie >= in pair`, `tie >= in last`, `neighbor order`, `no positive gate`, `fold sign x`, `rcp constant`, `no clamp x (sse)`, `no clamp y (sse)`, `no int16 wrap x`, `no int16 wrap y`, `no clamp x (decode)`, `no clamp y (decode)`, `decode fold <=`, `decode swap`.
- **Exhaustive parity (24,004,096 encode inputs + 33,554,432 decode pairs):**
  - 0 diffs across GCC Ship SSE2, Clang Ship SSE2, GCC SSE4.2, GCC AVX2, Clang AVX2, GCC Scalar, ARM64 default (QEMU), and ARM64 `-ffp-contract=off` (QEMU).
  - Independent `double` cosine reference unchanged (`min_cos_f64`: `0.999999991848` GCC x86-64, `0.999999991972` Clang / ARM64 `-ffp-contract=off`, `0.999999991837` ARM64 default; 0 outputs changed).
- **Complete cost audit (`size`, `nm -u`, `-fstack-usage` on minimal linked encode+decode program):**
  - GCC Ship SSE2: linked `.text` `3,986 B -> 3,328 B` (`-658 B`), stack `8 B -> 8 B` static (encode & decode), 0 new runtime helpers.
  - Clang Ship SSE2: linked `.text` `3,975 B -> 3,209 B` (`-766 B`), 0 new runtime helpers.
  - GCC AVX2: linked `.text` `3,724 B -> 2,971 B` (`-753 B`), encode stack `8 B -> 8 B`, decode stack `32 B -> 8 B` static, 0 new runtime helpers.
  - GCC Scalar: linked `.text` `3,986 B -> 3,952 B` (`-34 B`), stack `8 B -> 8 B` static, 0 new runtime helpers.
- **Quiet-host alternating pinned CPU-0 benchmarks (`taskset -c 0`, AMD Ryzen 9 7900X3D, x86-64 Linux 7.3.6-11-omarchy, governor `performance`, `CLOCK_THREAD_CPUTIME_ID`, 31 alternating AB/BA rounds after 5 warmup, host loadavg `15.08 -> 10.99`):**
  - GCC 16.2.1 Ship SSE2 (default):
    - `N=262,144` encode array `36.70 -> 21.04 ns/vec` (**1.74x**), decode array `9.15 -> 1.61 ns/vec` (**5.70x**), decode dep `19.95 -> 16.21 ns/vec` (**1.23x**), encode dep `51.50 -> 40.24 ns/vec` (**1.28x**)
    - `N=256x1024` (repeated, branch-predictor warm): encode array `32.54 -> 21.23 ns/vec` (**1.53x**), decode array `5.00 -> 2.00 ns/vec` (**2.50x**), encode dep `41.58 -> 35.48 ns/vec` (**1.17x**), decode dep `14.82 -> 16.48 ns/vec` (`0.90x`)
  - Clang 23.1.5 Ship SSE2:
    - `N=262,144`: encode array `24.58 -> 16.67 ns/vec` (**1.47x**), decode array `9.09 -> 4.34 ns/vec` (**2.09x**), encode dep `39.48 -> 34.43 ns/vec` (**1.15x**), decode dep `19.58 -> 20.81 ns/vec` (`0.94x`)
    - `N=256x1024`: encode array `23.65 -> 15.71 ns/vec` (**1.51x**), encode dep `36.75 -> 32.19 ns/vec` (**1.14x**), decode array `3.11 -> 4.16 ns/vec` (`0.75x`), decode dep `14.96 -> 16.07 ns/vec` (`0.93x`)
  - GCC 16.2.1 SSE4.2 (`-DUSE_SSE42=ON`):
    - `N=262,144`: encode array `29.96 -> 16.21 ns/vec` (**1.85x**), decode array `8.50 -> 1.25 ns/vec` (**6.79x**), decode dep `19.08 -> 15.14 ns/vec` (**1.26x**), encode dep `44.47 -> 34.14 ns/vec` (**1.30x**)
  - GCC 16.2.1 AVX2 (`-DUSE_AVX2=ON -ffp-contract=off`):
    - `N=262,144`: encode array `30.78 -> 16.30 ns/vec` (**1.89x**), decode array `8.29 -> 0.73 ns/vec` (**11.41x**), decode dep `19.17 -> 15.83 ns/vec` (**1.21x**), encode dep `45.38 -> 34.89 ns/vec` (**1.30x**)
  - Clang 23.1.5 AVX2 (`-DUSE_AVX2=ON -ffp-contract=off`):
    - `N=262,144`: encode array `21.93 -> 13.70 ns/vec` (**1.60x**), decode array `8.35 -> 3.32 ns/vec` (**2.51x**), decode dep `18.88 -> 16.89 ns/vec` (**1.12x**), encode dep `36.89 -> 31.62 ns/vec` (**1.17x**)
  - GCC 16.2.1 Scalar (`-DUSE_SSE=OFF`):
    - `N=262,144`: decode array `8.86 -> 1.55 ns/vec` (**5.71x**), decode dep `19.52 -> 15.84 ns/vec` (**1.23x**), encode array `35.64 -> 41.08 ns/vec` (`0.87x`), encode dep `50.08 -> 54.09 ns/vec` (`0.93x`)
  - Direct Rattle FFI (`N=262,144`, GCC `-ffp-contract=off -msse2`): encode `native=20.18 | rattle_base=24.18 | rattle_opt=32.83 ns/vec`; decode `native=9.39 | rattle_base=8.29 | rattle_opt=1.90 ns/vec`.
