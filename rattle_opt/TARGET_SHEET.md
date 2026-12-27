# Target Sheet: `appleseedhq/appleseed` (`foundation::CompressedUnitVector`)

## 1. Repository & Upstream Policy

- **Upstream URL:** `https://github.com/appleseedhq/appleseed`
- **Default / PR base branch:** `master` (HEAD verified at `c4ba828`, PR `#2939`)
- **Root license:** MIT (`LICENSE.txt`, Copyright 2010–2013 Francois Beaune / Jupiter Jazz Limited, 2014–2019 The appleseedhq Organization).
- **Per-file license headers:**
  - `src/appleseed/foundation/math/compressedunitvector.h`: MIT (Copyright 2018 Esteban Tovagliari, The appleseedhq Organization).
  - `src/appleseed/foundation/meta/tests/test_compressedunitvector.cpp`: MIT (Copyright 2018 Esteban Tovagliari, The appleseedhq Organization).
  - `src/appleseed/foundation/math/scalar.h`, `vector.h`, `foundation/platform/sse.h`, `compiler.h`: MIT.
  - **Copyleft boundary:** Fully permissive MIT across root and all target/included headers. `rattle-opt` MAY be sanitized and published on the fork for HTTP 200 proof links.
- **AI policy & contribution rules:**
  - No `CONTRIBUTING.md`, `AGENTS.md`, `CLAUDE.md`, or `.github/PULL_REQUEST_TEMPLATE.md` in repo; `docs/source/contributing/contributing.rst` and `README.md` link to wiki guidelines.
  - No AI ban, no DCO/CLA requirement, no issue-first gate.
- **Formatting & coding conventions:**
  - `.editorconfig`: UTF-8, 4-space indentation, LF, final newline, trim trailing whitespace.
  - Allman brace style (`{` on new line), `const`-qualified locals and parameters, `std::int16_t` / `std::uint32_t`, `1.0f` float literal suffixes, `#ifdef APPLESEED_USE_SSE` with `"foundation/platform/sse.h"` for x86 SSE2 intrinsics.
- **Compiler warning gates (`cmake/config/linux-gcc-clang.txt`, `CMakeLists.txt`):**
  - C++17 (`-std=c++17`, `CMAKE_CXX_EXTENSIONS OFF`).
  - `-Wall -Wno-switch -Wno-unknown-pragmas -Wno-sign-compare -Wno-unused-function -Wno-strict-aliasing -Wno-reorder -fno-math-errno -fPIC` and `-Werror` on `Debug`/`Release` (`WARNINGS_AS_ERRORS=ON`).
- **Work in flight (checked via `gh pr list --repo appleseedhq/appleseed --state all --limit 50`):**
  - Zero open or recent PRs touch `src/appleseed/foundation/math/compressedunitvector.h` or `src/appleseed/foundation/meta/tests/test_compressedunitvector.cpp`.

## 2. Intended Execution Environments & Build Matrix

| Target / Preset | Hot-Path Backend | Compiler / Arch | Default FP Contraction | Stack Constraints | Verification Method |
|---|---|---|---|---|---|
| Linux x86-64 Ship / Release (default) | SSE2 (`APPLESEED_USE_SSE`, `-msse2`) | GCC 16.2.1 (`-O3 -fgcse-las -fgcse-sm -fno-math-errno -msse2 -DNDEBUG`) | Off (no `-mfma`) | Header-only inline; baseline 8 B | Native run (AMD Ryzen 9 7900X3D) |
| Linux x86-64 Clang Ship / Release | SSE2 (`APPLESEED_USE_SSE`, `-msse2`) | Clang 23.1.5 (`-O3 -fno-math-errno -msse2 -DNDEBUG`) | Off (no `-mfma`) | Baseline 8 B | Native run |
| Linux x86-64 SSE4.2 (`-DUSE_SSE42=ON`) | SSE2 + SSE4.2 (`APPLESEED_USE_SSE42`, `-msse4.2`) | GCC / Clang | Off | Baseline 8 B | Native run |
| Linux x86-64 AVX2 (`-DUSE_AVX2=ON`) | SSE2 + AVX2 (`APPLESEED_USE_AVX2`, `-mavx2 -mfma -ffp-contract=off`) | GCC / Clang | Explicitly `-ffp-contract=off` per `linux-gcc-clang.txt:115` | Baseline 8 B | Native run |
| Linux x86-64 Scalar (`-DUSE_SSE=OFF`) | Portable scalar C++ fallback | GCC / Clang (`-O3 -fno-math-errno -DNDEBUG`, no `APPLESEED_USE_SSE`) | Off | Baseline 8 B | Native run |
| Linux ARM64 (`aarch64-linux-musl`) | Portable scalar C++ fallback | `zig cc` (Clang/LLVM aarch64) default & `-ffp-contract=off` | On by default; also checked off | Baseline small frame | Emulated run (`qemu-aarch64-static`, correctness only) |
| macOS / Windows MSVC | SSE2 on x86-64 (`USE_SSE=ON`), scalar on Apple Silicon | Apple Clang / MSVC | Apple Clang arm64 FMA on | Small inline frame | Not run on macOS/Windows hardware |

## 3. Configuration Options

| Option | Default | Effect on output | Effect on speed / memory | Upstream tests that build it |
|---|---|---|---|---|
| `CMAKE_BUILD_TYPE` | `Ship` (`Release` + `NDEBUG`) | None | `-O3 -fgcse-las -fgcse-sm` (GCC), `-O3` (Clang) | CI builds `Debug`; users ship `Ship`/`Release` |
| `USE_SSE` (`APPLESEED_USE_SSE`) | `ON` (x86/x86-64), `OFF` (non-x86) | None (0-diff under Regime B) | Enables SSE2 4-lane candidate path in `CompressedUnitVector` | Default on x86 |
| `USE_SSE42` (`APPLESEED_USE_SSE42`) | `OFF` | None | Adds `-msse4.2` (`floorss`/`roundps` available) | CI (`build-pr-linux.yaml:84`) |
| `USE_AVX2` (`APPLESEED_USE_AVX2`) | `OFF` | None (`-ffp-contract=off`) | Adds `-mavx2 -mfma -ffp-contract=off`, auto-vectorizes batch decode 8-wide | Optional build |
| `WARNINGS_AS_ERRORS` | `ON` (`Debug`/`Release`) | None | Adds `-Werror` | CI |

Note on full CMake build: `CMakeLists.txt:260` requires `Boost >= 1.86.00` along with OSL/OIIO/OpenEXR/OCIO/XercesC. With those dependencies provided in an isolated staging prefix (Boost 1.87, OIIO 2.5.18, OSL 1.13.12), the full `Ship` build (`libappleseed.so`, `appleseed.cli`) compiles and runs all 193 unit test suites (1,577 test cases, 415,409 assertions). `foundation/math/compressedunitvector.h` and `foundation/meta/tests/test_compressedunitvector.cpp` also compile standalone with zero external library dependencies for multi-compiler, sanitizer, and cross-architecture testing.

## 4. Shipped-Build Impact Truth Table

- **Target file:** `src/appleseed/foundation/math/compressedunitvector.h`
  - `foundation::CompressedUnitVector::CompressedUnitVector(const Vector3f& vec)` (octahedral 32-bit encoder)
  - `foundation::CompressedUnitVector::oct_decode(const ValueType bits[2])` (octahedral decoder, reached via `operator Vector3f() const`)
- **Real shipped callers:**
  - `src/appleseed/foundation/array/arraytraits.h:53,80` (`CompressedUnitVectorType`)
  - `src/appleseed/foundation/array/arraytraits.cpp:48,69` (`"unit_vector"`)
  - `src/appleseed/foundation/array/array.cpp:166` (`Array(CompressedUnitVectorType, ...)`)
  - `src/appleseed/foundation/array/applyvisitor.h:80,98` (`apply_visitor` over `Array` of `CompressedUnitVector`)
  - Public header installed when `INSTALL_HEADERS=ON` (default) for library/mesh normal compression users.
- **Bypass check:** No external library (Embree/OIIO/OSL) bypasses `foundation::CompressedUnitVector`; every user of `CompressedUnitVector` or `Array(CompressedUnitVectorType)` executes this header directly.

## 5. Numerical & Cross-Backend Contract

- **Regime:** **Regime B** — bit-exact IEEE-754 binary32 (`0 ULP` / `0` differing bits) against unmodified upstream when FP contraction is disabled (`-ffp-contract=off`, and default x86-64 `-msse2` where FMA is absent).
- **Two references:**
  1. **Compatibility reference (frozen oracle):** Unmodified upstream `CompressedUnitVector` on 262,177 inputs (33 boundary/edge vectors including axes, diagonals, negative zeros, hemisphere borders, and near-`32767` wrap cases + 262,144 uniform sphere vectors from `Xoroshiro128plus(349, 684658)` matching `test_compressedunitvector.cpp`) plus 131,072 exhaustive `int16_t` decode pairs (`-32768..32767` diagonal & anti-diagonal).
  2. **Independent accuracy reference:** Double-precision (`double`) normalized cosine similarity `dot(v, u) / (||v|| * ||u||)` computed directly from raw `Vector3f` inputs and decoded outputs. Baseline worst error across all 262,177 unit vectors: `min_cos_f64 = 0.999999991902` (`max(1 - cos) = 8.098e-9`).
- **Correctness audit of scouted bug hypotheses (`BACKPORT.md` §3):**
  - Tested axes, negative zeros, near-`32767` boundary sweeps (800,000 targeted boundary vectors), and 1,000,000 random unit vectors on unmodified upstream.
  - Because candidate `(i=0, j=0)` (and `(0, 1)` when `bits_y == -1`) always precedes any `32767 + 1 -> -32768` wrapped candidate and achieves `>= |dot|` on every unit vector, strict `>` tie-breaking prevents any hemisphere flip on unit vectors (`bad_count = 0`). Per `BACKPORT.md` §3, no upstream bug fix PR is opened; we preserve exact upstream semantics (0 differing outputs) as a pure performance optimization.

## 6. Stack Frame Budget

- Baseline (`g++ -O3 -fgcse-las -fgcse-sm -fno-math-errno -msse2 -DNDEBUG -DAPPLESEED_USE_SSE -fstack-usage`):
  - `CompressedUnitVector(const Vector3f&)`: `8` bytes static.
  - `operator Vector3f() const` / `oct_decode`: `8` bytes static.
- Budget: keep stack frame growth `<= 64` bytes (far below 4 KB / 8 KB thresholds).

## 7. Role of Rattle on Each Target

- **x86-64 Linux (`rattle_opt/`):** Proved scalar reference (`appleseed_base`) and SIMD-vectorized (`appleseed_opt`: 4-lane `f32x4` encode with branchless tree argmax + 8-lane `f32x8` branchless decode) Rattle kernels with `#![targets("x86_64-linux")]`, `#![total]`, `proved = True`, 0 axioms, 0 `unsafe`, and direct C++ FFI parity/benchmark harness against `libappleseed_rattle.so`.
- **All upstream platforms (x86-64 SSE2/AVX2, ARM64 scalar, macOS, Windows):** Clean native C++17 backport in `src/appleseed/foundation/math/compressedunitvector.h` with zero Rattle dependencies. Rattle proofs cover only the separate Rattle kernels in `rattle_opt/`.
