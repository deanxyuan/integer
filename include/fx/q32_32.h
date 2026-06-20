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

#include "detail/platform.h"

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
 * 从 int 构造。
 * 注意：int 通常为 32 位，左移 32 位后可能溢出 int64_t 的高位范围。
 * 建议对大整数值使用 from_double。
 */
static inline fx_q32_32 fx_q32_32_from_int(int n)
{
    fx_q32_32 r;
    r.raw = (int64_t)n << 32;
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
 * 转为 int，截断小数部分（向零取整）。
 * 例:  3.75 → 3,  -3.75 → -3
 */
static inline int fx_q32_32_to_int(fx_q32_32 x)
{
    return (int)(x.raw / (int64_t)4294967296);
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
    r.raw = (int64_t)(tmp >> 32);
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

    if (b.raw == 0) {
        if (a.raw == 0) return FX_Q32_32_ZERO;
        return (a.raw > 0) ? FX_Q32_32_MAX : FX_Q32_32_MIN;
    }

    fx_q32_32 r;
    __int128 tmp = (__int128)a.raw << 32;
    r.raw = (int64_t)(tmp / b.raw);
    return r;
}

/** 饱和乘法: clamp((__int128)a * b >> 32, MIN, MAX) */
static inline fx_q32_32 fx_q32_32_mul_sat(fx_q32_32 a, fx_q32_32 b)
{
    __int128 result = ((__int128)a.raw * b.raw) >> 32;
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

    if (b.raw == 0) {
        if (a.raw == 0) return FX_Q32_32_ZERO;
        return (a.raw > 0) ? FX_Q32_32_MAX : FX_Q32_32_MIN;
    }

    __int128 result = ((__int128)a.raw << 32) / b.raw;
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
 * 一元取负: -a
 * 特殊情况：-FX_Q32_32_MIN 会溢出，饱和到 FX_Q32_32_MAX。
 */
static inline fx_q32_32 fx_q32_32_neg(fx_q32_32 a)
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
 * 绝对值: |a|
 * 特殊情况：|FX_Q32_32_MIN| 会溢出，饱和到 FX_Q32_32_MAX。
 */
static inline fx_q32_32 fx_q32_32_abs(fx_q32_32 a)
{
    fx_q32_32 r;
    if (a.raw == INT64_MIN) {
        r.raw = INT64_MAX;
    } else {
        r.raw = (a.raw < 0) ? -a.raw : a.raw;
    }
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
 *  比较运算
 *
 *  直接比较 raw 值即可：int64_t 的有序性与 Q32.32 的有序性一致。
 * ============================================================================ */

/** a == b */
static inline int fx_q32_32_eq(fx_q32_32 a, fx_q32_32 b)
{
    return a.raw == b.raw;
}

/** a != b */
static inline int fx_q32_32_ne(fx_q32_32 a, fx_q32_32 b)
{
    return a.raw != b.raw;
}

/** a < b */
static inline int fx_q32_32_lt(fx_q32_32 a, fx_q32_32 b)
{
    return a.raw < b.raw;
}

/** a <= b */
static inline int fx_q32_32_le(fx_q32_32 a, fx_q32_32 b)
{
    return a.raw <= b.raw;
}

/** a > b */
static inline int fx_q32_32_gt(fx_q32_32 a, fx_q32_32 b)
{
    return a.raw > b.raw;
}

/** a >= b */
static inline int fx_q32_32_ge(fx_q32_32 a, fx_q32_32 b)
{
    return a.raw >= b.raw;
}

/**
 * 三路比较: a <=> b
 * 返回值: -1 (a < b), 0 (a == b), 1 (a > b)
 */
static inline int fx_q32_32_cmp(fx_q32_32 a, fx_q32_32 b)
{
    if (a.raw < b.raw) return -1;
    if (a.raw > b.raw) return 1;
    return 0;
}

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
