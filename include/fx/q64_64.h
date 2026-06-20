/**
 * @file q64_64.h
 * @brief Q64.64 定点数完整 C API
 *
 * Q64.64 格式：1 位符号 + 63 位整数 + 64 位小数
 *   - 范围:   [-2^63, 2^63) ≈ [-9.22e18, 9.22e18)
 *   - 精度:   1/2^64 ≈ 5.42e-20
 *   - 存储:   hi (int64_t, 整数部分含符号) + lo (uint64_t, 小数部分)
 *
 * 所有函数均为 static inline，零开销抽象。
 * 乘除法实现：
 *   - 若 FX_HAS_INT128 定义，使用 __int128
 *   - 否则使用手动 128 位算术（32 位分拆乘法 / 移位减法除法）
 */

#pragma once

#include <stdint.h>
#include <limits.h>
#include <float.h>

#include "detail/platform.h"

#if FX_DEBUG
#  include <assert.h>
#endif

/* ============================================================================
 *  依赖类型（在 types.h 中已定义，此处仅做前置声明检查）
 * ============================================================================ */

#ifndef FX_Q16_DEFINED
#define FX_Q16_DEFINED
/** Q16.16 定点数：raw 值的单位为 1/65536 */
typedef struct { int32_t raw; } fx_q16;
#endif

#ifndef FX_Q64_64_DEFINED
#define FX_Q64_64_DEFINED
/** Q64.64 定点数：hi 为整数部分（含符号），lo 为小数部分（无符号） */
typedef struct {
    int64_t  hi;
    uint64_t lo;
} fx_q64_64;
#endif

/* ============================================================================
 *  常量
 * ============================================================================ */

/* C99 compound literal vs C++ brace initialization */
#ifdef __cplusplus
/** 0.0 */
#define FX_Q64_64_ZERO  (fx_q64_64{ 0, 0 })
/** 1.0 */
#define FX_Q64_64_ONE   (fx_q64_64{ 1, 0 })
/** 0.5 */
#define FX_Q64_64_HALF  (fx_q64_64{ 0, (uint64_t)1 << 63 })
/** 最大正值 ≈ 2^63 - 1 + (2^64-1)/2^64 */
#define FX_Q64_64_MAX   (fx_q64_64{ INT64_MAX, UINT64_MAX })
/** 最小负值 = -2^63 */
#define FX_Q64_64_MIN   (fx_q64_64{ INT64_MIN, 0 })
#else
/** 0.0 */
#define FX_Q64_64_ZERO  ((fx_q64_64){ 0, 0 })
/** 1.0 */
#define FX_Q64_64_ONE   ((fx_q64_64){ 1, 0 })
/** 0.5 */
#define FX_Q64_64_HALF  ((fx_q64_64){ 0, (uint64_t)1 << 63 })
/** 最大正值 ≈ 2^63 - 1 + (2^64-1)/2^64 */
#define FX_Q64_64_MAX   ((fx_q64_64){ INT64_MAX, UINT64_MAX })
/** 最小负值 = -2^63 */
#define FX_Q64_64_MIN   ((fx_q64_64){ INT64_MIN, 0 })
#endif

/* ============================================================================
 *  构造与转换
 * ============================================================================ */

/**
 * 从原始 hi/lo 值构造。
 */
static inline fx_q64_64 fx_q64_64_from_raw(int64_t hi, uint64_t lo)
{
    fx_q64_64 r;
    r.hi = hi;
    r.lo = lo;
    return r;
}

/**
 * 从 int 构造。
 */
static inline fx_q64_64 fx_q64_64_from_int(int n)
{
    fx_q64_64 r;
    r.hi = (int64_t)n;
    r.lo = 0;
    return r;
}

/**
 * 从 int64_t 构造。
 */
static inline fx_q64_64 fx_q64_64_from_int64(int64_t n)
{
    fx_q64_64 r;
    r.hi = n;
    r.lo = 0;
    return r;
}

/**
 * 从 double 构造。
 * double 有 53 位尾数，对于 Q64.64 的 64 位小数精度可能不足。
 * 有效输入范围约为 [-2^63, 2^63)。
 * 使用 floor 语义：负数向下取整（如 -3.75 → hi=-4, lo=0.25*2^64）。
 */
static inline fx_q64_64 fx_q64_64_from_double(double d)
{
    fx_q64_64 r;
    int64_t int_part = (int64_t)d;
    /* 修正 truncation-toward-zero 为 floor */
    if (d < 0.0 && d != (double)int_part)
        int_part -= 1;
    r.hi = int_part;
    r.lo = (uint64_t)((d - (double)int_part) * 18446744073709551616.0);
    return r;
}

/**
 * 从 float 构造。
 * float 精度有限（约 7 位有效数字），对于 Q64.64 的精度严重不足。
 */
static inline fx_q64_64 fx_q64_64_from_float(float f)
{
    return fx_q64_64_from_double((double)f);
}

/** 转为 double（可能丢失低位精度）。 */
static inline double fx_q64_64_to_double(fx_q64_64 x)
{
    return (double)x.hi + (double)x.lo / 18446744073709551616.0;
}

/** 转为 float（严重丢失精度）。 */
static inline float fx_q64_64_to_float(fx_q64_64 x)
{
    return (float)fx_q64_64_to_double(x);
}

/**
 * 转为 int，截断小数部分（向零取整）。
 * 例:  3.75 → 3,  -3.75 → -3
 */
static inline int fx_q64_64_to_int(fx_q64_64 x)
{
    /* hi 存的是 floor；截断方向（向零）需要对负数 +1（当有小数部分时） */
    if (x.hi < 0 && x.lo != 0)
        return (int)(x.hi + 1);
    return (int)x.hi;
}

/**
 * 转为 int64_t，截断小数部分（向零取整）。
 */
static inline int64_t fx_q64_64_to_int64(fx_q64_64 x)
{
    if (x.hi < 0 && x.lo != 0)
        return x.hi + 1;
    return x.hi;
}

/* ============================================================================
 *  算术运算 — 加减法（不需中间类型）
 * ============================================================================ */

/** 加法: a + b */
static inline fx_q64_64 fx_q64_64_add(fx_q64_64 a, fx_q64_64 b)
{
    fx_q64_64 r;
    r.lo = a.lo + b.lo;
    r.hi = a.hi + b.hi + (r.lo < a.lo ? 1 : 0);
    return r;
}

/** 减法: a - b */
static inline fx_q64_64 fx_q64_64_sub(fx_q64_64 a, fx_q64_64 b)
{
    fx_q64_64 r;
    r.lo = a.lo - b.lo;
    r.hi = a.hi - b.hi - (a.lo < b.lo ? 1 : 0);
    return r;
}

/** 一元取负: -a（对 MIN 饱和到 MAX） */
static inline fx_q64_64 fx_q64_64_neg(fx_q64_64 a)
{
    /* Handle -(-2^63, 0): saturate to max value */
    if (a.hi == INT64_MIN && a.lo == 0) {
        fx_q64_64 r;
        r.hi = INT64_MAX;
        r.lo = UINT64_MAX;
        return r;
    }
    fx_q64_64 r;
    r.lo = ~a.lo + 1;
    r.hi = ~a.hi + (r.lo == 0 ? 1 : 0);
    return r;
}

/** 绝对值: |a| */
static inline fx_q64_64 fx_q64_64_abs(fx_q64_64 a)
{
    if (a.hi < 0)
        return fx_q64_64_neg(a);
    return a;
}

/* ============================================================================
 *  算术运算 — 乘除法
 * ============================================================================ */

#if defined(FX_HAS_INT128)

/**
 * 乘法: a * b
 * 使用 __int128 中间结果避免 64×64 溢出，再右移 64 位回到 Q64.64 格式。
 */
static inline fx_q64_64 fx_q64_64_mul(fx_q64_64 a, fx_q64_64 b)
{
    /* Reinterpret as 128-bit signed: (hi << 64) | lo */
    __int128 va = (((__int128)a.hi) << 64) | (__int128)(uint64_t)a.lo;
    __int128 vb = (((__int128)b.hi) << 64) | (__int128)(uint64_t)b.lo;
    __int128 result = (va * vb) >> 64;

    fx_q64_64 r;
    r.lo = (uint64_t)result;
    r.hi = (int64_t)(result >> 64);
    return r;
}

/**
 * 除法: a / b
 * 将被除数左移 64 位到 __int128 中再做整数除法。
 *
 * 除零行为：
 *   - a == 0  → FX_Q64_64_ZERO
 *   - a >  0  → FX_Q64_64_MAX
 *   - a <  0  → FX_Q64_64_MIN
 * FX_DEBUG 模式下同时触发 assert。
 */
static inline fx_q64_64 fx_q64_64_div(fx_q64_64 a, fx_q64_64 b)
{
#if FX_DEBUG
    assert((b.hi != 0 || b.lo != 0) && "fx_q64_64_div: division by zero");
#endif

    if (b.hi == 0 && b.lo == 0) {
        if (a.hi == 0 && a.lo == 0) return FX_Q64_64_ZERO;
        return (a.hi >= 0) ? FX_Q64_64_MAX : FX_Q64_64_MIN;
    }

    __int128 va = (((__int128)a.hi) << 64) | (__int128)(uint64_t)a.lo;
    __int128 vb = (((__int128)b.hi) << 64) | (__int128)(uint64_t)b.lo;
    __int128 result = (va << 64) / vb;

    fx_q64_64 r;
    r.lo = (uint64_t)result;
    r.hi = (int64_t)(result >> 64);
    return r;
}

/** 饱和乘法: clamp(a * b, MIN, MAX) */
static inline fx_q64_64 fx_q64_64_mul_sat(fx_q64_64 a, fx_q64_64 b)
{
    __int128 va = (((__int128)a.hi) << 64) | (__int128)(uint64_t)a.lo;
    __int128 vb = (((__int128)b.hi) << 64) | (__int128)(uint64_t)b.lo;
    __int128 result = (va * vb) >> 64;

    fx_q64_64 r;
    if (result > (((__int128)INT64_MAX << 64) | (__int128)UINT64_MAX)) {
        r.hi = INT64_MAX;
        r.lo = UINT64_MAX;
    } else if (result < ((__int128)INT64_MIN << 64)) {
        r.hi = INT64_MIN;
        r.lo = 0;
    } else {
        r.lo = (uint64_t)result;
        r.hi = (int64_t)(result >> 64);
    }
    return r;
}

/** 饱和除法: clamp((a << 64) / b, MIN, MAX) */
static inline fx_q64_64 fx_q64_64_div_sat(fx_q64_64 a, fx_q64_64 b)
{
#if FX_DEBUG
    assert((b.hi != 0 || b.lo != 0) && "fx_q64_64_div_sat: division by zero");
#endif

    if (b.hi == 0 && b.lo == 0) {
        if (a.hi == 0 && a.lo == 0) return FX_Q64_64_ZERO;
        return (a.hi >= 0) ? FX_Q64_64_MAX : FX_Q64_64_MIN;
    }

    __int128 va = (((__int128)a.hi) << 64) | (__int128)(uint64_t)a.lo;
    __int128 vb = (((__int128)b.hi) << 64) | (__int128)(uint64_t)b.lo;
    __int128 result = (va << 64) / vb;

    fx_q64_64 r;
    if (result > (((__int128)INT64_MAX << 64) | (__int128)UINT64_MAX)) {
        r.hi = INT64_MAX;
        r.lo = UINT64_MAX;
    } else if (result < ((__int128)INT64_MIN << 64)) {
        r.hi = INT64_MIN;
        r.lo = 0;
    } else {
        r.lo = (uint64_t)result;
        r.hi = (int64_t)(result >> 64);
    }
    return r;
}

#else /* !FX_HAS_INT128 — MSVC software implementation */

/*
 * Helper: unsigned 64×64 → 128 multiply (32-bit decomposition).
 * Result is *hi:*lo = a * b.
 */
static inline void fx__mul64(uint64_t a, uint64_t b,
                              uint64_t* hi, uint64_t* lo)
{
    uint64_t a_lo = (uint32_t)a;
    uint64_t a_hi = a >> 32;
    uint64_t b_lo = (uint32_t)b;
    uint64_t b_hi = b >> 32;

    uint64_t m0 = a_lo * b_lo;
    uint64_t m1 = a_lo * b_hi;
    uint64_t m2 = a_hi * b_lo;
    uint64_t m3 = a_hi * b_hi;

    uint64_t middle = (m0 >> 32) + (uint32_t)m1 + (uint32_t)m2;
    *lo = (m0 & 0xFFFFFFFF) | (middle << 32);
    *hi = m3 + (m1 >> 32) + (m2 >> 32) + (middle >> 32);
}

/**
 * 乘法: a * b (software 128-bit multiply)
 *
 * 利用恒等式:
 *   A = Ah*2^64 + Al,  B = Bh*2^64 + Bl
 *   A*B = Ah*Bh*2^128 + (Ah*Bl+Al*Bh)*2^64 + Al*Bl
 *   (A*B)>>64 = Ah*Bh*2^64 + (Ah*Bl+Al*Bh) + (Al*Bl)>>64
 *
 * 使用 fx__mul64 做 4 次 64×64→128 乘法。
 */
static inline fx_q64_64 fx_q64_64_mul(fx_q64_64 a, fx_q64_64 b)
{
    int neg = ((a.hi < 0) != (b.hi < 0));

    /* 取绝对值 */
    uint64_t al = a.lo;
    uint64_t ah = (uint64_t)a.hi;
    if (a.hi < 0) {
        al = ~al + 1;
        ah = ~ah + (al == 0 ? 1 : 0);
    }
    uint64_t bl = b.lo;
    uint64_t bh = (uint64_t)b.hi;
    if (b.hi < 0) {
        bl = ~bl + 1;
        bh = ~bh + (bl == 0 ? 1 : 0);
    }

    /* Al * Bl → t1_hi:t1_lo */
    uint64_t t1_hi, t1_lo;
    fx__mul64(al, bl, &t1_hi, &t1_lo);

    /* Ah * Bl → t2_hi:t2_lo */
    uint64_t t2_hi, t2_lo;
    fx__mul64(ah, bl, &t2_hi, &t2_lo);

    /* Al * Bh → t3_hi:t3_lo */
    uint64_t t3_hi, t3_lo;
    fx__mul64(al, bh, &t3_hi, &t3_lo);

    /* 中间和: t2 + t3 + t1_hi (进位) */
    uint64_t mid_lo = t2_lo + t3_lo;
    uint64_t mid_carry = (mid_lo < t2_lo) ? 1 : 0;
    mid_lo += t1_hi;
    if (mid_lo < t1_hi) mid_carry++;
    uint64_t mid_hi = t2_hi + t3_hi + mid_carry;

    /* Ah * Bh → t4_hi:t4_lo */
    uint64_t t4_hi, t4_lo;
    fx__mul64(ah, bh, &t4_hi, &t4_lo);

    /* 结果: res_hi = t4_lo + mid_hi,  res_lo = mid_lo */
    uint64_t res_lo = mid_lo;
    uint64_t res_hi = t4_lo + mid_hi;
    /* (t4_hi 是超出 128 位的溢出，忽略) */

    /* 恢复符号 */
    if (neg) {
        res_lo = ~res_lo + 1;
        res_hi = ~res_hi + (res_lo == 0 ? 1 : 0);
    }

    fx_q64_64 r;
    r.hi = (int64_t)res_hi;
    r.lo = res_lo;
    return r;
}

/**
 * 除法: a / b (software 128-bit division)
 *
 * Q64.64 除法等价于: result = (|a| << 64) / |b| （无符号整数除法）。
 * 被除数 |a| << 64 是一个最高 192 位的数，低 64 位为 0。
 * 使用恢复余数法（shift-and-subtract）逐位计算商。
 */
static inline fx_q64_64 fx_q64_64_div(fx_q64_64 a, fx_q64_64 b)
{
#if FX_DEBUG
    assert((b.hi != 0 || b.lo != 0) && "fx_q64_64_div: division by zero");
#endif

    if (b.hi == 0 && b.lo == 0) {
        if (a.hi == 0 && a.lo == 0) return FX_Q64_64_ZERO;
        return (a.hi >= 0) ? FX_Q64_64_MAX : FX_Q64_64_MIN;
    }

    int neg = ((a.hi < 0) != (b.hi < 0));

    /* 取绝对值 */
    uint64_t da_lo = a.lo;
    uint64_t da_hi = (uint64_t)a.hi;
    if (a.hi < 0) {
        da_lo = ~da_lo + 1;
        da_hi = ~da_hi + (da_lo == 0 ? 1 : 0);
    }
    uint64_t db_lo = b.lo;
    uint64_t db_hi = (uint64_t)b.hi;
    if (b.hi < 0) {
        db_lo = ~db_lo + 1;
        db_hi = ~db_hi + (db_lo == 0 ? 1 : 0);
    }

    if (da_hi == 0 && da_lo == 0)
        return FX_Q64_64_ZERO;

    /*
     * 找被除数 (|a| << 64) 的最高位。
     * |a| 的最高位在 da_hi（如果有）或 da_lo 中，
     * 左移 64 后偏移 +64。
     */
    int shift = 0;
    if (da_hi != 0) {
        for (int i = 63; i >= 0; i--) {
            if (da_hi & ((uint64_t)1 << i)) { shift = i + 128; break; }
        }
    } else {
        for (int i = 63; i >= 0; i--) {
            if (da_lo & ((uint64_t)1 << i)) { shift = i + 64; break; }
        }
    }

    /* 恢复余数法: 被除数 = |a| << 64, 即 [da_hi, da_lo, 0(64位)] */
    uint64_t rem_hi = 0, rem_lo = 0;
    uint64_t q_hi = 0, q_lo = 0;

    for (int i = shift; i >= 0; i--) {
        /* remainder <<= 1 */
        rem_hi = (rem_hi << 1) | (rem_lo >> 63);
        rem_lo <<= 1;

        /* 被除数第 i 位移入 remainder 最低位 */
        if (i >= 128) {
            /* 来自 da_hi */
            if (da_hi & ((uint64_t)1 << (i - 128)))
                rem_lo |= 1;
        } else if (i >= 64) {
            /* 来自 da_lo */
            if (da_lo & ((uint64_t)1 << (i - 64)))
                rem_lo |= 1;
        }
        /* i < 64: 来自 << 64 填充的零位，不设置 */

        /* 比较 remainder >= divisor */
        int rcmp;
        if (rem_hi != db_hi)
            rcmp = (rem_hi < db_hi) ? -1 : 1;
        else
            rcmp = (rem_lo < db_lo) ? -1 : (rem_lo > db_lo) ? 1 : 0;

        if (rcmp >= 0) {
            /* remainder -= divisor */
            uint64_t borrow = (rem_lo < db_lo) ? 1 : 0;
            rem_lo -= db_lo;
            rem_hi -= db_hi + borrow;

            /* 设置商的第 i 位（只取低 128 位） */
            if (i < 128) {
                if (i >= 64)
                    q_hi |= ((uint64_t)1 << (i - 64));
                else
                    q_lo |= ((uint64_t)1 << i);
            }
        }
    }

    /* 恢复符号 */
    if (neg) {
        q_lo = ~q_lo + 1;
        q_hi = ~q_hi + (q_lo == 0 ? 1 : 0);
    }

    fx_q64_64 r;
    r.hi = (int64_t)q_hi;
    r.lo = q_lo;
    return r;
}

/** 饱和乘法（软件实现） */
static inline fx_q64_64 fx_q64_64_mul_sat(fx_q64_64 a, fx_q64_64 b)
{
    fx_q64_64 r = fx_q64_64_mul(a, b);
    /* 溢出检测：同号相乘得正，异号得负 */
    int a_neg = (a.hi < 0);
    int b_neg = (b.hi < 0);
    int r_neg = (r.hi < 0);
    int expected_neg = (a_neg != b_neg);
    if (r_neg != expected_neg) {
        return expected_neg ? FX_Q64_64_MIN : FX_Q64_64_MAX;
    }
    return r;
}

/** 饱和除法（软件实现） */
static inline fx_q64_64 fx_q64_64_div_sat(fx_q64_64 a, fx_q64_64 b)
{
    if (b.hi == 0 && b.lo == 0) {
        if (a.hi == 0 && a.lo == 0) return FX_Q64_64_ZERO;
        return (a.hi >= 0) ? FX_Q64_64_MAX : FX_Q64_64_MIN;
    }
    return fx_q64_64_div(a, b);
}

#endif /* FX_HAS_INT128 */

/* ============================================================================
 *  比较运算
 *
 *  比较逻辑：先比较 hi（有符号），hi 相同时比较 lo（无符号）。
 * ============================================================================ */

/** a == b */
static inline int fx_q64_64_eq(fx_q64_64 a, fx_q64_64 b)
{
    return a.hi == b.hi && a.lo == b.lo;
}

/** a != b */
static inline int fx_q64_64_ne(fx_q64_64 a, fx_q64_64 b)
{
    return a.hi != b.hi || a.lo != b.lo;
}

/** a < b */
static inline int fx_q64_64_lt(fx_q64_64 a, fx_q64_64 b)
{
    if (a.hi != b.hi) return a.hi < b.hi;
    return a.lo < b.lo;
}

/** a <= b */
static inline int fx_q64_64_le(fx_q64_64 a, fx_q64_64 b)
{
    if (a.hi != b.hi) return a.hi < b.hi;
    return a.lo <= b.lo;
}

/** a > b */
static inline int fx_q64_64_gt(fx_q64_64 a, fx_q64_64 b)
{
    if (a.hi != b.hi) return a.hi > b.hi;
    return a.lo > b.lo;
}

/** a >= b */
static inline int fx_q64_64_ge(fx_q64_64 a, fx_q64_64 b)
{
    if (a.hi != b.hi) return a.hi > b.hi;
    return a.lo >= b.lo;
}

/**
 * 三路比较: a <=> b
 * 返回值: -1 (a < b), 0 (a == b), 1 (a > b)
 */
static inline int fx_q64_64_cmp(fx_q64_64 a, fx_q64_64 b)
{
    if (a.hi != b.hi) return (a.hi < b.hi) ? -1 : 1;
    if (a.lo < b.lo) return -1;
    if (a.lo > b.lo) return 1;
    return 0;
}

/* ============================================================================
 *  格式互转
 * ============================================================================ */

/**
 * Q64.64 → Q16.16
 * 取 Q64.64 的整数部分（hi）作为 Q16.16 的整数部分，
 * 取 Q64.64 小数部分（lo）的高 16 位作为 Q16.16 的小数部分。
 * 结果可能溢出 Q16.16 的范围（用户保证输入范围）。
 */
static inline fx_q16 fx_q64_64_to_q16(fx_q64_64 x)
{
    fx_q16 r;
    /* 整数部分：取 hi 的低 16 位（含符号），左移 16 位 */
    int32_t int_part = (int32_t)((uint64_t)x.hi << 16);
    /* 小数部分：取 lo 的高 16 位 */
    int32_t frac_part = (int32_t)(x.lo >> 48);
    r.raw = int_part | (frac_part & 0xFFFF);
    return r;
}

/**
 * Q16.16 → Q64.64
 * Q16.16 的整数部分（算术右移 16）扩展到 Q64.64 的 hi，
 * Q16.16 的小数部分（低 16 位）左移 48 位到 Q64.64 的 lo。
 */
static inline fx_q64_64 fx_q16_to_q64_64(fx_q16 x)
{
    fx_q64_64 r;
    r.hi = (int64_t)(x.raw >> 16);   /* 算术右移，保留符号 */
    /* 小数部分：低 16 位左移 48 位 */
    r.lo = (uint64_t)(uint32_t)(x.raw & 0xFFFF) << 48;
    return r;
}

/* ============================================================================
 *  位操作
 * ============================================================================ */

/**
 * 提取整数部分（floor 语义，向负无穷取整）。
 * hi 本身就是 floor 值。
 * 例:  3.75  →  3
 *      -3.75 → -4
 */
static inline int64_t fx_q64_64_integer_part(fx_q64_64 a)
{
    return a.hi;
}

/**
 * 提取小数部分的原始位（无符号，范围 [0, 2^64-1]）。
 */
static inline uint64_t fx_q64_64_fractional_part(fx_q64_64 a)
{
    return a.lo;
}
