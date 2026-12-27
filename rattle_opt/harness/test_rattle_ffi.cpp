// SPDX-License-Identifier: MIT
// Direct C++ FFI parity and pinned CPU-0 benchmark harness comparing
// appleseed's native `foundation::CompressedUnitVector` against the proved
// Rattle kernels (`appleseed_base` and `appleseed_opt`) in `libappleseed_rattle.so`.

#include "foundation/math/compressedunitvector.h"
#include "foundation/math/rng/distribution.h"
#include "foundation/math/rng/xoroshiro128plus.h"
#include "foundation/math/sampling/mappings.h"
#include "appleseed_rattle.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <vector>

using namespace foundation;

static inline double thread_cpu_us()
{
    struct timespec ts;
    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &ts);
    return ts.tv_sec * 1e6 + ts.tv_nsec * 1e-3;
}

static inline double median_of(std::vector<double> v)
{
    std::sort(v.begin(), v.end());
    return v[v.size() / 2];
}

__attribute__((noinline))
static void native_encode_batch(const float* src, std::int16_t* dst, const size_t n)
{
    for (size_t i = 0; i < n; ++i)
    {
        const Vector3f v(src[3 * i], src[3 * i + 1], src[3 * i + 2]);
        const CompressedUnitVector c(v);
        std::memcpy(dst + 2 * i, &c, 4);
    }
}

__attribute__((noinline))
static void native_decode_batch(const std::int16_t* src, float* dst, const size_t n)
{
    for (size_t i = 0; i < n; ++i)
    {
        CompressedUnitVector c;
        std::memcpy(&c, src + 2 * i, 4);
        const Vector3f v(c);
        dst[3 * i] = v[0];
        dst[3 * i + 1] = v[1];
        dst[3 * i + 2] = v[2];
    }
}

int main(int argc, char** argv)
{
    bool run_bench = false;
    for (int a = 1; a < argc; ++a)
    {
        if (std::strcmp(argv[a], "--bench") == 0)
            run_bench = true;
    }

    // 1. Build deterministic test vector suite (33 edge vectors + 262,144 uniform sphere vectors).
    std::vector<Vector3f> vecs;
    const Vector3f edges[] = {
        {1.0f, 0.0f, 0.0f}, {-1.0f, 0.0f, 0.0f},
        {0.0f, 1.0f, 0.0f}, {0.0f, -1.0f, 0.0f},
        {0.0f, 0.0f, 1.0f}, {0.0f, 0.0f, -1.0f},
        {-0.0f, 0.0f, 1.0f}, {0.0f, -0.0f, -1.0f},
        {1.0f, -0.0f, -0.0f}, {-0.0f, 1.0f, -0.0f},
        normalize(Vector3f(1.0f, 1.0f, 1.0f)),
        normalize(Vector3f(-1.0f, 1.0f, 1.0f)),
        normalize(Vector3f(1.0f, -1.0f, 1.0f)),
        normalize(Vector3f(-1.0f, -1.0f, 1.0f)),
        normalize(Vector3f(1.0f, 1.0f, -1.0f)),
        normalize(Vector3f(-1.0f, 1.0f, -1.0f)),
        normalize(Vector3f(1.0f, -1.0f, -1.0f)),
        normalize(Vector3f(-1.0f, -1.0f, -1.0f)),
        normalize(Vector3f(1.0f, 0.0f, -0.5f)),
        normalize(Vector3f(0.0f, 1.0f, -0.5f)),
        normalize(Vector3f(-1.0f, 0.0f, -0.5f)),
        normalize(Vector3f(0.0f, -1.0f, -0.5f)),
        normalize(Vector3f(1.0f, 1e-7f, 0.0f)),
        normalize(Vector3f(1.0f, -1e-7f, 0.0f)),
        normalize(Vector3f(1.0f, 0.0f, 1e-7f)),
        normalize(Vector3f(1.0f, 0.0f, -1e-7f)),
        normalize(Vector3f(1.0f, -1e-8f, 1e-8f)),
        normalize(Vector3f(1e-7f, 1e-7f, -1.0f)),
        normalize(Vector3f(-1e-7f, -1e-7f, -1.0f)),
        normalize(Vector3f(0.5f, 0.5f, 0.0f)),
        normalize(Vector3f(-0.5f, 0.5f, 0.0f)),
        normalize(Vector3f(0.5f, -0.5f, 0.0f)),
        normalize(Vector3f(-0.5f, -0.5f, 0.0f)),
    };
    for (const auto& e : edges) vecs.push_back(e);

    Xoroshiro128plus rng(349, 684658);
    for (size_t i = 0; i < 262144; ++i)
    {
        const Vector2f s(rand_float1(rng), rand_float1(rng));
        vecs.push_back(sample_sphere_uniform(s));
    }

    const size_t N = vecs.size();
    std::vector<float> src_f(N * 3);
    for (size_t i = 0; i < N; ++i)
    {
        src_f[3 * i] = vecs[i][0];
        src_f[3 * i + 1] = vecs[i][1];
        src_f[3 * i + 2] = vecs[i][2];
    }

    std::vector<std::int16_t> enc_nat(N * 2), enc_rb(N * 2), enc_ro(N * 2);
    std::vector<float> dec_nat(N * 3), dec_rb(N * 3), dec_ro(N * 3);

    native_encode_batch(src_f.data(), enc_nat.data(), N);
    appleseed_oct_encode_base(src_f.data(), src_f.size(), enc_rb.data(), enc_rb.size(), N);
    appleseed_oct_encode_opt(src_f.data(), src_f.size(), enc_ro.data(), enc_ro.size(), N);

    native_decode_batch(enc_nat.data(), dec_nat.data(), N);
    appleseed_oct_decode_base(enc_rb.data(), enc_rb.size(), dec_rb.data(), dec_rb.size(), N);
    appleseed_oct_decode_opt(enc_ro.data(), enc_ro.size(), dec_ro.data(), dec_ro.size(), N);

    size_t diff_enc_rb = 0, diff_enc_ro = 0, diff_dec_rb = 0, diff_dec_ro = 0;
    for (size_t i = 0; i < N * 2; ++i)
    {
        if (enc_nat[i] != enc_rb[i]) ++diff_enc_rb;
        if (enc_nat[i] != enc_ro[i]) ++diff_enc_ro;
    }
    for (size_t i = 0; i < N * 3; ++i)
    {
        if (std::memcmp(&dec_nat[i], &dec_rb[i], 4) != 0) ++diff_dec_rb;
        if (std::memcmp(&dec_nat[i], &dec_ro[i], 4) != 0) ++diff_dec_ro;
    }

    // Exhaustive int16 decode parity (131,072 pairs across all 65,536 int16 values)
    const size_t NE = 65536 * 2;
    std::vector<std::int16_t> edge_bits(NE * 2);
    for (size_t idx = 0; idx < 65536; ++idx)
    {
        const std::int16_t b = static_cast<std::int16_t>(static_cast<int>(idx) - 32768);
        const std::int16_t nb = static_cast<std::int16_t>(-static_cast<int>(b) - 1);
        edge_bits[4 * idx + 0] = b;
        edge_bits[4 * idx + 1] = b;
        edge_bits[4 * idx + 2] = b;
        edge_bits[4 * idx + 3] = nb;
    }
    std::vector<float> edge_nat(NE * 3), edge_rb(NE * 3), edge_ro(NE * 3);
    native_decode_batch(edge_bits.data(), edge_nat.data(), NE);
    appleseed_oct_decode_base(edge_bits.data(), edge_bits.size(), edge_rb.data(), edge_rb.size(), NE);
    appleseed_oct_decode_opt(edge_bits.data(), edge_bits.size(), edge_ro.data(), edge_ro.size(), NE);
    size_t diff_edge_rb = 0, diff_edge_ro = 0;
    for (size_t i = 0; i < NE * 3; ++i)
    {
        if (std::memcmp(&edge_nat[i], &edge_rb[i], 4) != 0) ++diff_edge_rb;
        if (std::memcmp(&edge_nat[i], &edge_ro[i], 4) != 0) ++diff_edge_ro;
    }

    std::printf(
        "FFI Parity (N=%zu + %zu edge decode): enc_rb=%zu enc_ro=%zu dec_rb=%zu dec_ro=%zu edge_rb=%zu edge_ro=%zu\n",
        N, NE, diff_enc_rb, diff_enc_ro, diff_dec_rb, diff_dec_ro, diff_edge_rb, diff_edge_ro);

    if (diff_enc_rb || diff_enc_ro || diff_dec_rb || diff_dec_ro || diff_edge_rb || diff_edge_ro)
    {
        std::fprintf(stderr, "ERROR: FFI parity mismatch!\n");
        return 1;
    }

    if (run_bench)
    {
        const size_t BN = 262144;
        const float* bsrc = src_f.data() + 33 * 3;
        std::vector<double> t_en, t_erb, t_ero, t_dn, t_drb, t_dro;
        for (int r = 0; r < 25; ++r)
        {
            double t0 = thread_cpu_us();
            native_encode_batch(bsrc, enc_nat.data(), BN);
            double t1 = thread_cpu_us();
            appleseed_oct_encode_base(bsrc, BN * 3, enc_rb.data(), BN * 2, BN);
            double t2 = thread_cpu_us();
            appleseed_oct_encode_opt(bsrc, BN * 3, enc_ro.data(), BN * 2, BN);
            double t3 = thread_cpu_us();
            native_decode_batch(enc_nat.data(), dec_nat.data(), BN);
            double t4 = thread_cpu_us();
            appleseed_oct_decode_base(enc_rb.data(), BN * 2, dec_rb.data(), BN * 3, BN);
            double t5 = thread_cpu_us();
            appleseed_oct_decode_opt(enc_ro.data(), BN * 2, dec_ro.data(), BN * 3, BN);
            double t6 = thread_cpu_us();
            if (r >= 5)
            {
                t_en.push_back(t1 - t0);
                t_erb.push_back(t2 - t1);
                t_ero.push_back(t3 - t2);
                t_dn.push_back(t4 - t3);
                t_drb.push_back(t5 - t4);
                t_dro.push_back(t6 - t5);
            }
        }
        std::printf(
            "BENCH ENCODE (N=%zu, median ns/vec): native=%.2f | rattle_base=%.2f | rattle_opt=%.2f\n",
            BN, median_of(t_en) * 1000.0 / BN, median_of(t_erb) * 1000.0 / BN, median_of(t_ero) * 1000.0 / BN);
        std::printf(
            "BENCH DECODE (N=%zu, median ns/vec): native=%.2f | rattle_base=%.2f | rattle_opt=%.2f\n",
            BN, median_of(t_dn) * 1000.0 / BN, median_of(t_drb) * 1000.0 / BN, median_of(t_dro) * 1000.0 / BN);
    }

    return 0;
}
