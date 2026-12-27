/* SPDX-License-Identifier: MIT */
#ifndef APPLESEED_RATTLE_H
#define APPLESEED_RATTLE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Encode `n` unit 3D float vectors (`src_len == n * 3`, non-NULL) into
 * `n` octahedral int16 pairs (`dst_len == n * 2`, non-NULL, non-aliasing).
 * Scalar reference proved in `//base:appleseed_base`.
 */
void appleseed_oct_encode_base(
    const float* src_ptr, size_t src_len,
    int16_t* dst_ptr, size_t dst_len,
    size_t n);

/*
 * Encode `n` unit 3D float vectors (`src_len == n * 3`, non-NULL) into
 * `n` octahedral int16 pairs (`dst_len == n * 2`, non-NULL, non-aliasing).
 * 4-lane SIMD + branchless tree-argmax kernel proved in `//opt:appleseed_opt`.
 */
void appleseed_oct_encode_opt(
    const float* src_ptr, size_t src_len,
    int16_t* dst_ptr, size_t dst_len,
    size_t n);

/*
 * Decode `n` octahedral int16 pairs (`src_len == n * 2`, non-NULL) into
 * `n` unit 3D float vectors (`dst_len == n * 3`, non-NULL, non-aliasing).
 * Scalar reference proved in `//base:appleseed_base`.
 */
void appleseed_oct_decode_base(
    const int16_t* src_ptr, size_t src_len,
    float* dst_ptr, size_t dst_len,
    size_t n);

/*
 * Decode `n` octahedral int16 pairs (`src_len == n * 2`, non-NULL) into
 * `n` unit 3D float vectors (`dst_len == n * 3`, non-NULL, non-aliasing).
 * 8-wide AVX2 branchless kernel proved in `//opt:appleseed_opt`.
 */
void appleseed_oct_decode_opt(
    const int16_t* src_ptr, size_t src_len,
    float* dst_ptr, size_t dst_len,
    size_t n);

#ifdef __cplusplus
}
#endif

#endif /* APPLESEED_RATTLE_H */
