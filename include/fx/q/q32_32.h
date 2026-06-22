/**
 * @file q32_32.h
 * @brief Q32.32 定点数完整 C API
 *
 * Q32.32 格式：1 位符号 + 31 位整数 + 32 位小数
 *   - 范围:   [-2147483648.0, 2147483647.9999999998]
 *   - 精度:   1/4294967296 ≈ 2.33e-10
 *   - 存储:   单个 int64_t，高 32 位整数（含符号），低 32 位小数
 *
 * 所有函数均为 static inline，零开销抽象。
 * 加减法直接在 int64_t 上操作，不需中间类型。
 * 乘除法需要 128 位中间结果：
 *   - 若 FX_HAS_INT128 定义，使用 __int128
 *   - 否则乘法/除法不可用（后续 SG-6 补全软件实现）
 */

#pragma once

#include <stdint.h>
#include <limits.h>

#include "fx/detail/platform.h"

#if FX_DEBUG
#  include <assert.h>
#endif

/* ============================================================================
 *  类型定义（在 types.h 中已定义，此处仅做前置声明检查）
 * ============================================================================ */

#ifndef FX_Q32_32_DEFINED
#define FX_Q32_32_DEFINED
/** Q32.32 定点数：raw 值的单位为 1/4294967296 */
typedef struct { int64_t raw; } fx_q32_32;
#endif

/* ============================================================================
 *  常量
 * ============================================================================ */

/* C99 compound literal vs C++ brace initialization */
#ifdef __cplusplus
/** 0.0 */
#define FX_Q32_32_ZERO  (fx_q32_32{ 0 })
/** 1.0 */
#define FX_Q32_32_ONE   (fx_q32_32{ (int64_t)1 << 32 })
/** 0.5 */
#define FX_Q32_32_HALF  (fx_q32_32{ (int64_t)1 << 31 })
/** 最大正值 ≈ 2147483647.9999999998 */
#define FX_Q32_32_MAX   (fx_q32_32{ INT64_MAX })
/** 最小负值 = -2147483648.0 */
#define FX_Q32_32_MIN   (fx_q32_32{ INT64_MIN })
#else
/** 0.0 */
#define FX_Q32_32_ZERO  ((fx_q32_32){ 0 })
/** 1.0 */
#define FX_Q32_32_ONE   ((fx_q32_32){ (int64_t)1 << 32 })
/** 0.5 */
#define FX_Q32_32_HALF  ((fx_q32_32){ (int64_t)1 << 31 })
/** 最大正值 ≈ 2147483647.9999999998 */
#define FX_Q32_32_MAX   ((fx_q32_32){ INT64_MAX })
/** 最小负值 = -2147483648.0 */
#define FX_Q32_32_MIN   ((fx_q32_32){ INT64_MIN })
#endif

/* ============================================================================
 *  构造与转换
 * ============================================================================ */

/**
 * 从原始 int64_t 值构造。
 * raw 的单位为 1/4294967296。
 */
static inline fx_q32_32 fx_q32_32_from_raw(int64_t raw)
{
    fx_q32_32 r;
    r.raw = raw;
    return r;
}

/**
 * 从 int64_t 构造。
 * 注意：左移 32 位后可能溢出 int64_t 的高位范围。
 * 建议对大整数值使用 from_double。
 */
static inline fx_q32_32 fx_q32_32_from_int(int64_t n)
{
    fx_q32_32 r;
    r.raw = n << 32;
    return r;
}

/**
 * 从 float 构造。
 * float 精度有限（约 7 位有效数字），对于 Q32.32 的精度可能不足。
 * 超出 Q32.32 表示范围的值会被饱和截断到 INT64_MAX / INT64_MIN。
 */
static inline fx_q32_32 fx_q32_32_from_float(float f)
{
    float scaled = f * 4294967296.0f;
    if (scaled != scaled) { fx_q32_32 r = {0}; return r; }
    fx_q32_32 r;
    if (scaled >= (float)INT64_MAX) {
        r.raw = INT64_MAX;
    } else if (scaled <= (float)INT64_MIN) {
        r.raw = INT64_MIN;
    } else {
        r.raw = (int64_t)scaled;
    }
    return r;
}

/**
 * 从 double 构造。
 * 超出 Q32.32 表示范围的值会被饱和截断到 INT64_MAX / INT64_MIN。
 */
static inline fx_q32_32 fx_q32_32_from_double(double d)
{
    double scaled = d * 4294967296.0;
    if (scaled != scaled) { fx_q32_32 r = {0}; return r; }
    fx_q32_32 r;
    if (scaled >= (double)INT64_MAX) {
        r.raw = INT64_MAX;
    } else if (scaled <= (double)INT64_MIN) {
        r.raw = INT64_MIN;
    } else {
        r.raw = (int64_t)scaled;
    }
    return r;
}

/** 转为 float（可能丢失低位精度）。 */
static inline float fx_q32_32_to_float(fx_q32_32 x)
{
    return (float)x.raw / 4294967296.0f;
}

/** 转为 double（保留全部 64 位精度）。 */
static inline double fx_q32_32_to_double(fx_q32_32 x)
{
    return (double)x.raw / 4294967296.0;
}

/**
 * 转为 int64_t，截断小数部分（向零取整）。
 * 例:  3.75 → 3,  -3.75 → -3
 */
static inline int64_t fx_q32_32_to_int(fx_q32_32 x)
{
    return x.raw / (int64_t)4294967296;
}

/* ============================================================================
 *  算术运算 — 加减法（不需中间类型）
 * ============================================================================ */

/** 加法: a + b */
static inline fx_q32_32 fx_q32_32_add(fx_q32_32 a, fx_q32_32 b)
{
    fx_q32_32 r;
    r.raw = a.raw + b.raw;
    return r;
}

/** 减法: a - b */
static inline fx_q32_32 fx_q32_32_sub(fx_q32_32 a, fx_q32_32 b)
{
    fx_q32_32 r;
    r.raw = a.raw - b.raw;
    return r;
}

/* ============================================================================
 *  算术运算 — 乘除法（需要 128 位中间结果）
 * ============================================================================ */

#if defined(FX_HAS_INT128)

/**
 * 乘法: a * b
 * 使用 __int128 中间结果避免 64×64 溢出，再右移 32 位回到 Q32.32 格式。
 */
static inline fx_q32_32 fx_q32_32_mul(fx_q32_32 a, fx_q32_32 b)
{
    fx_q32_32 r;
    __int128 tmp = (__int128)a.raw * b.raw;
    r.raw = (int64_t)((tmp + ((__int128)1 << 31)) >> 32);
    return r;
}

/**
 * 除法: a / b
 * 将被除数左移 32 位到 __int128 中再做整数除法。
 *
 * 除零行为：
 *   - a == 0  → FX_Q32_32_ZERO
 *   - a >  0  → FX_Q32_32_MAX
 *   - a <  0  → FX_Q32_32_MIN
 * FX_DEBUG 模式下同时触发 assert。
 */
static inline fx_q32_32 fx_q32_32_div(fx_q32_32 a, fx_q32_32 b)
{
#if FX_DEBUG
    assert(b.raw != 0 && "fx_q32_32_div: division by zero");
#endif

    if (FX_UNLIKELY(b.raw == 0)) {
        if (a.raw == 0) return FX_Q32_32_ZERO;
        return (a.raw > 0) ? FX_Q32_32_MAX : FX_Q32_32_MIN;
    }

    fx_q32_32 r;
    __int128 tmp = (__int128)a.raw << 32;
    __int128 offset = (tmp ^ b.raw) >= 0 ? (b.raw / 2) : -(b.raw / 2);
    r.raw = (int64_t)((tmp + offset) / b.raw);
    return r;
}

/** 饱和乘法: clamp((__int128)a * b >> 32, MIN, MAX) */
static inline fx_q32_32 fx_q32_32_mul_sat(fx_q32_32 a, fx_q32_32 b)
{
    __int128 result = (((__int128)a.raw * b.raw) + ((__int128)1 << 31)) >> 32;
    fx_q32_32 r;
    if (result > INT64_MAX) {
        r.raw = INT64_MAX;
    } else if (result < INT64_MIN) {
        r.raw = INT64_MIN;
    } else {
        r.raw = (int64_t)result;
    }
    return r;
}

/**
 * 饱和除法: clamp(((__int128)a << 32) / b, MIN, MAX)
 *
 * 除零行为：
 *   - a == 0  → FX_Q32_32_ZERO
 *   - a >  0  → FX_Q32_32_MAX
 *   - a <  0  → FX_Q32_32_MIN
 * FX_DEBUG 模式下同时触发 assert。
 */
static inline fx_q32_32 fx_q32_32_div_sat(fx_q32_32 a, fx_q32_32 b)
{
#if FX_DEBUG
    assert(b.raw != 0 && "fx_q32_32_div_sat: division by zero");
#endif

    if (FX_UNLIKELY(b.raw == 0)) {
        if (a.raw == 0) return FX_Q32_32_ZERO;
        return (a.raw > 0) ? FX_Q32_32_MAX : FX_Q32_32_MIN;
    }

    __int128 tmp = (__int128)a.raw << 32;
    __int128 offset = (tmp ^ b.raw) >= 0 ? (b.raw / 2) : -(b.raw / 2);
    __int128 result = (tmp + offset) / b.raw;
    fx_q32_32 r;
    if (result > INT64_MAX) {
        r.raw = INT64_MAX;
    } else if (result < INT64_MIN) {
        r.raw = INT64_MIN;
    } else {
        r.raw = (int64_t)result;
    }
    return r;
}

#else /* !FX_HAS_INT128 */

/*
 * 无 128 位整数支持时，乘除法暂不可用。
 * 后续 SG-6 将补全软件实现（基于 fx_int128）。
 * 用户可通过 #if defined(FX_HAS_INT128) 在调用侧做条件编译。
 */

#endif /* FX_HAS_INT128 */

/**
 * 一元取负（饱和）: -a
 * 特殊情况：-FX_Q32_32_MIN 会溢出，饱和到 FX_Q32_32_MAX。
 */
static inline fx_q32_32 fx_q32_32_neg_sat(fx_q32_32 a)
{
    fx_q32_32 r;
    if (a.raw == INT64_MIN) {
        r.raw = INT64_MAX;
    } else {
        r.raw = -a.raw;
    }
    return r;
}

/**
 * 一元取负: -a
 * 注意：-FX_Q32_32_MIN 会溢出（结果仍为 INT64_MIN）。
 */
static inline fx_q32_32 fx_q32_32_neg(fx_q32_32 a)
{
    fx_q32_32 r;
    r.raw = -a.raw;
    return r;
}

/**
 * 绝对值（饱和）: |a|
 * 特殊情况：|FX_Q32_32_MIN| 会溢出，饱和到 FX_Q32_32_MAX。
 */
static inline fx_q32_32 fx_q32_32_abs_sat(fx_q32_32 a)
{
    fx_q32_32 r;
    if (a.raw == INT64_MIN) {
        r.raw = INT64_MAX;
    } else {
        r.raw = (a.raw < 0) ? -a.raw : a.raw;
    }
    return r;
}

/**
 * 绝对值: |a|
 * 注意：|FX_Q32_32_MIN| 会溢出（结果仍为 INT64_MIN）。
 */
static inline fx_q32_32 fx_q32_32_abs(fx_q32_32 a)
{
    fx_q32_32 r;
    r.raw = (a.raw < 0) ? -a.raw : a.raw;
    return r;
}

/* ============================================================================
 *  饱和算术 — 加减法（_sat 后缀）
 *
 *  加减法不需要中间类型，但需要检测 int64_t 的溢出。
 *  使用无符号算术检测溢出。
 * ============================================================================ */

/** 饱和加法: clamp(a + b, MIN, MAX) */
static inline fx_q32_32 fx_q32_32_add_sat(fx_q32_32 a, fx_q32_32 b)
{
    fx_q32_32 r;
    r.raw = a.raw + b.raw;
    /* 溢出检测：同号相加可能溢出 */
    if (a.raw > 0 && b.raw > 0 && r.raw < 0) {
        r.raw = INT64_MAX;
    } else if (a.raw < 0 && b.raw < 0 && r.raw > 0) {
        r.raw = INT64_MIN;
    }
    return r;
}

/** 饱和减法: clamp(a - b, MIN, MAX) */
static inline fx_q32_32 fx_q32_32_sub_sat(fx_q32_32 a, fx_q32_32 b)
{
    fx_q32_32 r;
    r.raw = a.raw - b.raw;
    /* 溢出检测：正-负可能溢出正方向，负-正可能溢出负方向 */
    if (a.raw > 0 && b.raw < 0 && r.raw < 0) {
        r.raw = INT64_MAX;
    } else if (a.raw < 0 && b.raw > 0 && r.raw > 0) {
        r.raw = INT64_MIN;
    }
    return r;
}

/* ============================================================================
 *  比较运算、查询、工具函数（由 q_template.h 生成）
 * ============================================================================ */

#undef  FX_Q_NAME
#undef  FX_Q_INT_TYPE
#define FX_Q_NAME    q32_32
#define FX_Q_INT_TYPE int64_t
#include "fx/detail/q_template.h"

/* ============================================================================
 *  位操作
 * ============================================================================ */

/**
 * 提取整数部分（含符号位）。
 * 使用算术右移，负数向负无穷取整。
 * 例:  3.75  →  3
 *      -3.75 → -4  （算术右移 = floor）
 */
static inline int64_t fx_q32_32_integer_part(fx_q32_32 a)
{
    return a.raw >> 32;
}

/**
 * 提取小数部分的原始位（无符号，范围 [0, 4294967295]）。
 * 对于负数，返回二进制补码低 32 位。
 */
static inline int64_t fx_q32_32_fractional_part(fx_q32_32 a)
{
    return a.raw & 0xFFFFFFFF;
}

/* ============================================================================
 *  取整函数
 * ============================================================================ */

/**
 * 向负无穷取整（floor）。
 * 例:  3.75 →  3.0,  -3.75 → -4.0
 */
static inline fx_q32_32 fx_q32_32_floor(fx_q32_32 a)
{
    fx_q32_32 r;
    r.raw = a.raw & ~((int64_t)0xFFFFFFFF);
    return r;
}

/**
 * 向正无穷取整（ceil）。
 * 例:  3.25 →  4.0,  -3.25 → -3.0
 */
static inline fx_q32_32 fx_q32_32_ceil(fx_q32_32 a)
{
    fx_q32_32 r;
    if ((a.raw & 0xFFFFFFFF) == 0) {
        r.raw = a.raw;
    } else if (a.raw > 0) {
#if defined(FX_HAS_INT128)
        __int128 result = (__int128)(a.raw & ~((int64_t)0xFFFFFFFF)) + ((__int128)1 << 32);
        r.raw = (int64_t)result;
#else
        /* Overflow check: if base is > INT64_MAX - (1<<32), saturate */
        int64_t base = a.raw & ~((int64_t)0xFFFFFFFF);
        if (base > INT64_MAX - ((int64_t)1 << 32)) {
            r.raw = INT64_MAX;
        } else {
            r.raw = base + ((int64_t)1 << 32);
        }
#endif
    } else {
        r.raw = a.raw & ~((int64_t)0xFFFFFFFF);
    }
    return r;
}

/**
 * 四舍五入到最近整数（HALF_UP，即 0.5 向正无穷方向舍入）。
 * 例:  3.5  →  4.0,  3.49 →  3.0,  -3.5 → -3.0
 */
static inline fx_q32_32 fx_q32_32_round(fx_q32_32 a)
{
    fx_q32_32 r;
    if (a.raw >= 0) {
#if defined(FX_HAS_INT128)
        __int128 biased = (__int128)a.raw + ((__int128)1 << 31);
        r.raw = (int64_t)(biased & ~((__int128)0xFFFFFFFF));
        if (biased > INT64_MAX) {
            r.raw = INT64_MAX & ~((int64_t)0xFFFFFFFF);
        }
#else
        /* Pre-check: if a.raw > INT64_MAX - (1<<31), biased overflows */
        if (a.raw > INT64_MAX - ((int64_t)1 << 31)) {
            r.raw = INT64_MAX & ~((int64_t)0xFFFFFFFF);
        } else {
            int64_t biased = a.raw + ((int64_t)1 << 31);
            r.raw = biased & ~((int64_t)0xFFFFFFFF);
        }
#endif
    } else {
        /* Exact integer: no rounding needed */
        if ((a.raw & 0xFFFFFFFF) == 0) return a;
#if defined(FX_HAS_INT128)
        __int128 biased = (__int128)a.raw - ((__int128)1 << 31);
        r.raw = (int64_t)(biased & ~((__int128)0xFFFFFFFF));
        if (biased & (int64_t)0xFFFFFFFF) r.raw += ((int64_t)1 << 32);
#else
        /* Pre-check: if a.raw < INT64_MIN + (1<<31), biased overflows */
        if (a.raw < INT64_MIN + ((int64_t)1 << 31)) {
            r.raw = INT64_MIN;
        } else {
            int64_t biased = a.raw - ((int64_t)1 << 31);
            r.raw = biased & ~((int64_t)0xFFFFFFFF);
            if (biased & (int64_t)0xFFFFFFFF) r.raw += ((int64_t)1 << 32);
        }
#endif
    }
    return r;
}

/**
 * 截断小数部分（向零取整）。
 * 例:  3.75 →  3.0,  -3.75 → -3.0
 */
static inline fx_q32_32 fx_q32_32_trunc(fx_q32_32 a)
{
    fx_q32_32 r;
    r.raw = a.raw & ~((int64_t)0xFFFFFFFF);
    /* Negative with fractional part: round toward zero */
    if (a.raw < 0 && (a.raw & 0xFFFFFFFF) != 0) {
#if defined(FX_HAS_INT128)
        __int128 result = (__int128)r.raw + ((__int128)1 << 32);
        r.raw = (int64_t)result;
#else
        if (r.raw > INT64_MAX - ((int64_t)1 << 32)) {
            r.raw = INT64_MAX;
        } else {
            r.raw += ((int64_t)1 << 32);
        }
#endif
    }
    return r;
}

