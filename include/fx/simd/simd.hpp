/**
 * @file simd.hpp
 * @brief Integer 定点数库 - SIMD 批量运算 C++ API
 *
 * 通过 namespace fx 提供批量运算的 C++ 包装，
 * 自动选择最优 SIMD 实现（SSE2 / 标量回退）。
 */

#pragma once

#include <cstddef>
#include <type_traits>

#include "fx/q/fixed_point.hpp"

/* 引入 C SIMD 运算实现 */
#ifdef __cplusplus
extern "C" {
#endif

#include "fx/simd/simd_ops.h"

#ifdef __cplusplus
}
#endif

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

/* ============================================================================
 *  Decimal batch operations
 *
 *  十进制定点数批量运算通过 C API 提供（SIMD 加速）。
 *  C++ decimal<P,S,R> 的存储类型与 C fx_dec_*_TY 不同（P<=9 时 C++ 用 int32，
 *  C 始终用 int64），因此不提供通用 C++ 模板包装。
 *
 *  可用函数（fx/simd/simd_dec_ops.h）：
 *    fx_dec_n9_2_add_array / fx_dec_n9_2_sub_array
 *    fx_dec_n18_2_add_array / fx_dec_n18_2_sub_array
 *    fx_dec_n18_4_add_array / fx_dec_n18_4_sub_array
 *    fx_dec_n18_6_add_array / fx_dec_n18_6_sub_array
 *    fx_dec_n18_8_add_array / fx_dec_n18_8_sub_array
 *    fx_dec_n19_2_add_array / fx_dec_n19_2_sub_array  (scalar only)
 *    fx_dec_n19_4_add_array / fx_dec_n19_4_sub_array  (scalar only)
 *    fx_dec_n19_6_add_array / fx_dec_n19_6_sub_array  (scalar only)
 * ============================================================================ */

} // namespace fx
