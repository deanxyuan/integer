/**
 * @file simd_ops.h
 * @brief Q16.16 批量运算接口（SIMD 加速）
 *
 * 对每种运算提供：
 *   - 标量回退（始终可用）
 *   - SSE2 路径（4-wide int32，x86/x64）
 *   - 条件编译自动选择最优实现
 *
 * 超越函数（sqrt/sin/cos）的 SIMD 化较复杂，初始版本使用标量回退，
 * 后续可通过多项式逼近或 Newton-Raphson SIMD 化进一步优化。
 */

#pragma once

#include <stddef.h>

#include "fx/q/q16.h"
#include "fx/math/math_sqrt.h"
#include "fx/math/math_trig.h"
#include "fx/detail/simd.h"

/* ============================================================================
 *  批量加法
 * ============================================================================ */

#if FX_HAS_SSE2

/**
 * Q16.16 批量加法（SSE2 路径）。
 * 一次处理 4 个 int32，使用 _mm_add_epi32。
 */
static inline void fx_q16_add_array(const fx_q16* a, const fx_q16* b,
                                     fx_q16* out, size_t count)
{
    size_t i = 0;

    /* SSE2: 4 个 int32 一组 */
    for (; i + 4 <= count; i += 4) {
        __m128i va = _mm_loadu_si128((const __m128i*)(a + i));
        __m128i vb = _mm_loadu_si128((const __m128i*)(b + i));
        __m128i vr = _mm_add_epi32(va, vb);
        _mm_storeu_si128((__m128i*)(out + i), vr);
    }

    /* 标量处理剩余元素 */
    for (; i < count; i++) {
        out[i].raw = a[i].raw + b[i].raw;
    }
}

#else /* 标量回退 */

static inline void fx_q16_add_array(const fx_q16* a, const fx_q16* b,
                                     fx_q16* out, size_t count)
{
    size_t i;
    for (i = 0; i < count; i++) {
        out[i].raw = a[i].raw + b[i].raw;
    }
}

#endif /* FX_HAS_SSE2 */

/* ============================================================================
 *  批量减法
 * ============================================================================ */

#if FX_HAS_SSE2

/**
 * Q16.16 批量减法（SSE2 路径）。
 * 一次处理 4 个 int32，使用 _mm_sub_epi32。
 */
static inline void fx_q16_sub_array(const fx_q16* a, const fx_q16* b,
                                    fx_q16* out, size_t count)
{
    size_t i = 0;

    /* SSE2: 4 个 int32 一组 */
    for (; i + 4 <= count; i += 4) {
        __m128i va = _mm_loadu_si128((const __m128i*)(a + i));
        __m128i vb = _mm_loadu_si128((const __m128i*)(b + i));
        __m128i vr = _mm_sub_epi32(va, vb);
        _mm_storeu_si128((__m128i*)(out + i), vr);
    }

    /* 标量处理剩余元素 */
    for (; i < count; i++) {
        out[i].raw = a[i].raw - b[i].raw;
    }
}

#else /* 标量回退 */

static inline void fx_q16_sub_array(const fx_q16* a, const fx_q16* b,
                                    fx_q16* out, size_t count)
{
    size_t i;
    for (i = 0; i < count; i++) {
        out[i].raw = a[i].raw - b[i].raw;
    }
}

#endif /* FX_HAS_SSE2 */

/* ============================================================================
 *  批量乘法
 *
 *  SSE2 没有 32×32→32 有符号乘法指令（_mm_mul_epi32 是 SSE4.1）。
 *  使用 16 位乘法指令组合实现 32×32 乘法过于复杂且容易出错，
 *  初始版本采用标量回退保证正确性。
 *  后续优化方向：
 *    - SSE4.1: 使用 _mm_mul_epi32 直接做 32×32→64 有符号乘法
 *    - AVX2: 使用 _mm256_mul_epi32 8-wide 处理
 * ============================================================================ */

#if FX_HAS_SSE41

/**
 * Q16.16 批量乘法（SSE4.1 路径）。
 * 使用 _mm_mul_epi32 做 32×32→64 有符号乘法，右移 16 位后打包回 int32。
 */
static inline void fx_q16_mul_array(const fx_q16* a, const fx_q16* b,
                                     fx_q16* out, size_t count)
{
    size_t i = 0;

    for (; i + 4 <= count; i += 4) {
        __m128i va = _mm_loadu_si128((const __m128i*)(a + i));
        __m128i vb = _mm_loadu_si128((const __m128i*)(b + i));

        /* 偶数索引 (0, 2): 32×32→64 乘法 */
        __m128i prod_even = _mm_mul_epi32(va, vb);

        /* 奇数索引 (1, 3): shuffle 到偶数位置后乘法 */
        __m128i va_odd = _mm_shuffle_epi32(va, _MM_SHUFFLE(2, 3, 0, 1));
        __m128i vb_odd = _mm_shuffle_epi32(vb, _MM_SHUFFLE(2, 3, 0, 1));
        __m128i prod_odd = _mm_mul_epi32(va_odd, vb_odd);

        /* Q16.16 格式: 右移 16 位 */
        prod_even = _mm_srli_epi64(prod_even, 16);
        prod_odd  = _mm_srli_epi64(prod_odd, 16);

        /* 打包: 取每个 64 位结果的低 32 位，交错合并。
         * prod_even 低 32 位已在 64 位 lane 的 [31:0]，直接用掩码保留
         * 位置 0 和 2；prod_odd 左移 32 位将低 32 位移至位置 1 和 3，
         * 再用掩码保留。最后 OR 合并。 */
        prod_even = _mm_and_si128(prod_even, _mm_set_epi32(0, -1, 0, -1));
        prod_odd  = _mm_slli_epi64(prod_odd, 32);
        prod_odd  = _mm_and_si128(prod_odd, _mm_set_epi32(-1, 0, -1, 0));
        __m128i vr = _mm_or_si128(prod_even, prod_odd);

        _mm_storeu_si128((__m128i*)(out + i), vr);
    }

    /* 标量处理剩余元素 */
    for (; i < count; i++) {
        int64_t prod = (int64_t)a[i].raw * b[i].raw;
        out[i].raw = (int32_t)(prod >> 16);
    }
}

#else /* 标量回退 */

/**
 * Q16.16 批量乘法（标量回退）。
 * out[i] = (a[i] * b[i]) >> 16
 */
static inline void fx_q16_mul_array(const fx_q16* a, const fx_q16* b,
                                     fx_q16* out, size_t count)
{
    size_t i;
    for (i = 0; i < count; i++) {
        int64_t prod = (int64_t)a[i].raw * b[i].raw;
        out[i].raw = (int32_t)(prod >> 16);
    }
}

#endif /* FX_HAS_SSE41 */

/* ============================================================================
 *  批量 sqrt
 *
 *  超越函数的 SIMD 化较复杂（需要 Newton-Raphson 迭代向量化）。
 *  初始版本：标量回退，逐元素调用 fx_q16_sqrt。
 *  后续优化方向：用 _mm_cvtepi32_pd 转 double 做 _mm_sqrt_pd 再转回。
 * ============================================================================ */

/**
 * Q16.16 批量平方根。
 * 当前使用标量回退，逐元素调用 fx_q16_sqrt。
 */
static inline void fx_q16_sqrt_array(const fx_q16* in, fx_q16* out, size_t count)
{
    size_t i;
    for (i = 0; i < count; i++) {
        out[i] = fx_q16_sqrt(in[i]);
    }
}

/* ============================================================================
 *  批量 sin / cos
 *
 *  超越函数使用查表 + 线性插值，SIMD 化需要 gather 指令（SSE2 不支持）。
 *  初始版本：标量回退。
 *  后续优化方向：用多项式逼近（如 Chebyshev）替代查表，可自然向量化。
 * ============================================================================ */

/**
 * Q16.16 批量正弦函数。
 * 当前使用标量回退，逐元素调用 fx_q16_sin。
 */
static inline void fx_q16_sin_array(const fx_q16* in, fx_q16* out, size_t count)
{
    size_t i;
    for (i = 0; i < count; i++) {
        out[i] = fx_q16_sin(in[i]);
    }
}

/**
 * Q16.16 批量余弦函数。
 * 当前使用标量回退，逐元素调用 fx_q16_cos。
 */
static inline void fx_q16_cos_array(const fx_q16* in, fx_q16* out, size_t count)
{
    size_t i;
    for (i = 0; i < count; i++) {
        out[i] = fx_q16_cos(in[i]);
    }
}

/* 十进制批量运算 */
#include "fx/simd/simd_dec_ops.h"
