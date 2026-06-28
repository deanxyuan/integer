/**
 * @file simd_dec_ops.h
 * @brief Decimal fixed-point batch operations（SIMD 加速）
 *
 * 为所有十进制类型提供 add_array 和 sub_array。
 * P<=18 类型（int64 存储）：SSE2 2-wide int64，标量回退。
 * P=19 类型（__int128 存储）：仅标量。
 */

#pragma once

#include <stddef.h>
#include <stdint.h>

#include "fx/detail/simd.h"
#include "fx/decimal/n9_2.h"
#include "fx/decimal/n18_2.h"
#include "fx/decimal/n18_4.h"
#include "fx/decimal/n18_6.h"
#include "fx/decimal/n18_8.h"
#include "fx/decimal/n19_2.h"
#include "fx/decimal/n19_4.h"
#include "fx/decimal/n19_6.h"

/* ============================================================================
 *  内部通用 int64 批量操作（SSE2 / 标量回退）
 * ============================================================================ */

#if FX_HAS_SSE2

static inline void fx_dec_add_array_i64(const int64_t* a, const int64_t* b,
                                         int64_t* out, size_t count)
{
    size_t i = 0;
    for (; i + 2 <= count; i += 2) {
        __m128i va = _mm_loadu_si128((const __m128i*)(a + i));
        __m128i vb = _mm_loadu_si128((const __m128i*)(b + i));
        __m128i vr = _mm_add_epi64(va, vb);
        _mm_storeu_si128((__m128i*)(out + i), vr);
    }
    for (; i < count; i++) {
        out[i] = a[i] + b[i];
    }
}

static inline void fx_dec_sub_array_i64(const int64_t* a, const int64_t* b,
                                         int64_t* out, size_t count)
{
    size_t i = 0;
    for (; i + 2 <= count; i += 2) {
        __m128i va = _mm_loadu_si128((const __m128i*)(a + i));
        __m128i vb = _mm_loadu_si128((const __m128i*)(b + i));
        __m128i vr = _mm_sub_epi64(va, vb);
        _mm_storeu_si128((__m128i*)(out + i), vr);
    }
    for (; i < count; i++) {
        out[i] = a[i] - b[i];
    }
}

#else /* 标量回退 */

static inline void fx_dec_add_array_i64(const int64_t* a, const int64_t* b,
                                         int64_t* out, size_t count)
{
    size_t i;
    for (i = 0; i < count; i++) {
        out[i] = a[i] + b[i];
    }
}

static inline void fx_dec_sub_array_i64(const int64_t* a, const int64_t* b,
                                         int64_t* out, size_t count)
{
    size_t i;
    for (i = 0; i < count; i++) {
        out[i] = a[i] - b[i];
    }
}

#endif /* FX_HAS_SSE2 */

/* ============================================================================
 *  P<=18 类型：通过 int64 转发（内存布局兼容）
 * ============================================================================ */

#define FX_DEC_BATCH_DEFINE_I64(ty) \
    static inline void ty##_add_array(const ty* a, const ty* b, \
                                      ty* out, size_t count) \
    { \
        /* 注: ty 结构仅包含 { int64_t raw }，与 int64_t 内存布局相同。         \
         * 以下转型严格别名违规（-fstrict-aliasing 下为 UB），                  \
         * 但所有主流编译器在 SSE intrinsic 路径上均正确处理。                   \
         * 若需完全合规，可用 memcpy 或 __may_alias__ 属性。 */                 \
        fx_dec_add_array_i64((const int64_t*)a, (const int64_t*)b, \
                             (int64_t*)out, count); \
    } \
    static inline void ty##_sub_array(const ty* a, const ty* b, \
                                      ty* out, size_t count) \
    { \
        fx_dec_sub_array_i64((const int64_t*)a, (const int64_t*)b, \
                             (int64_t*)out, count); \
    }

FX_DEC_BATCH_DEFINE_I64(fx_dec_n9_2)
FX_DEC_BATCH_DEFINE_I64(fx_dec_n18_2)
FX_DEC_BATCH_DEFINE_I64(fx_dec_n18_4)
FX_DEC_BATCH_DEFINE_I64(fx_dec_n18_6)
FX_DEC_BATCH_DEFINE_I64(fx_dec_n18_8)

/* ============================================================================
 *  P=19 类型：__int128 标量实现
 * ============================================================================ */

#if defined(FX_HAS_INT128)

#define FX_DEC_BATCH_DEFINE_I128(ty) \
    static inline void ty##_add_array(const ty* a, const ty* b, \
                                      ty* out, size_t count) \
    { \
        size_t i; \
        for (i = 0; i < count; i++) { \
            out[i].raw = a[i].raw + b[i].raw; \
        } \
    } \
    static inline void ty##_sub_array(const ty* a, const ty* b, \
                                      ty* out, size_t count) \
    { \
        size_t i; \
        for (i = 0; i < count; i++) { \
            out[i].raw = a[i].raw - b[i].raw; \
        } \
    }

FX_DEC_BATCH_DEFINE_I128(fx_dec_n19_2)
FX_DEC_BATCH_DEFINE_I128(fx_dec_n19_4)
FX_DEC_BATCH_DEFINE_I128(fx_dec_n19_6)

#endif /* FX_HAS_INT128 */
