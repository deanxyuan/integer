/**
 * @file simd.hpp
 * @brief Integer 定点数库 - SIMD 批量运算 C++ API
 *
 * 通过 namespace fx 提供批量运算的 C++ 包装，
 * 自动选择最优 SIMD 实现（SSE2 / 标量回退）。
 */

#pragma once

#include "fx/q/fixed_point.hpp"

/* 引入 C SIMD 运算实现 */
#ifdef __cplusplus
extern "C" {
#endif

#include "fx/simd/simd_ops.h"

#ifdef __cplusplus
}
#endif

#include <cstddef>
#include <type_traits>

namespace fx {

/* ABI 兼容性检查：确保 C++ q16 和 C fx_q16 的内存布局一致 */
static_assert(sizeof(q16) == sizeof(fx_q16),
              "q16 and fx_q16 must have the same size for C/C++ ABI compatibility");
static_assert(std::is_standard_layout<q16>::value,
              "q16 must be a standard-layout type for C/C++ ABI compatibility");
static_assert(alignof(q16) == alignof(fx_q16),
              "q16 and fx_q16 must have the same alignment for C/C++ ABI compatibility");

/**
 * Q16.16 批量加法。
 * out[i] = a[i] + b[i]
 */
inline void add_array(const q16* a, const q16* b, q16* out, size_t count)
{
    fx_q16_add_array((const fx_q16*)a, (const fx_q16*)b, (fx_q16*)out, count);
}

/**
 * Q16.16 批量减法。
 * out[i] = a[i] - b[i]
 */
inline void sub_array(const q16* a, const q16* b, q16* out, size_t count)
{
    fx_q16_sub_array((const fx_q16*)a, (const fx_q16*)b, (fx_q16*)out, count);
}

/**
 * Q16.16 批量乘法。
 * out[i] = (a[i] * b[i]) >> 16   （Q16.16 定点乘法）
 */
inline void mul_array(const q16* a, const q16* b, q16* out, size_t count)
{
    fx_q16_mul_array((const fx_q16*)a, (const fx_q16*)b, (fx_q16*)out, count);
}

/**
 * Q16.16 批量平方根。
 * out[i] = sqrt(in[i])
 */
inline void sqrt_array(const q16* in, q16* out, size_t count)
{
    fx_q16_sqrt_array((const fx_q16*)in, (fx_q16*)out, count);
}

/**
 * Q16.16 批量正弦函数。
 * out[i] = sin(in[i])
 */
inline void sin_array(const q16* in, q16* out, size_t count)
{
    fx_q16_sin_array((const fx_q16*)in, (fx_q16*)out, count);
}

/**
 * Q16.16 批量余弦函数。
 * out[i] = cos(in[i])
 */
inline void cos_array(const q16* in, q16* out, size_t count)
{
    fx_q16_cos_array((const fx_q16*)in, (fx_q16*)out, count);
}

} // namespace fx
