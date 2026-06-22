/**
 * @file q16.h
 * @brief Q16.16 定点数完整 C API
 *
 * Q16.16 格式：1 位符号 + 15 位整数 + 16 位小数
 *   - 范围:   [-32768.0, 32767.99998]
 *   - 精度:   1/65536 ≈ 0.0000153
 *   - 存储:   单个 int32_t，高 16 位整数（含符号），低 16 位小数
 *
 * 所有函数均为 static inline，零开销抽象。
 * 普通算术不检测溢出（用户自行保证输入范围）；
 * 带 _sat 后缀的版本使用 int64_t 中间结果并做饱和截断。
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

#ifndef FX_Q16_DEFINED
#define FX_Q16_DEFINED
/** Q16.16 定点数：raw 值的单位为 1/65536 */
typedef struct { int32_t raw; } fx_q16;
#endif

/* ============================================================================
 *  常量
 * ============================================================================ */

/* 三角函数/超越函数常用常量（raw 值，非 fx_q16 结构体） */
/** pi in Q16.16 ≈ 3.14159 * 65536 = 205887 */
#define FX_Q16_PI        205887
/** 2*pi in Q16.16 */
#define FX_Q16_2PI       411775
/** pi/2 in Q16.16 */
#define FX_Q16_HALF_PI   102944

/* C99 compound literal vs C++ brace initialization */
#ifdef __cplusplus
/** 0.0 */
#define FX_Q16_ZERO  (fx_q16{ 0 })
/** 1.0 */
#define FX_Q16_ONE   (fx_q16{ 65536 })       /* 1 << 16 */
/** 0.5 */
#define FX_Q16_HALF  (fx_q16{ 32768 })       /* 1 << 15 */
/** 最大正值 ≈ 32767.99998 */
#define FX_Q16_MAX   (fx_q16{ INT32_MAX })
/** 最小负值 = -32768.0 */
#define FX_Q16_MIN   (fx_q16{ INT32_MIN })
#else
/** 0.0 */
#define FX_Q16_ZERO  ((fx_q16){ 0 })
/** 1.0 */
#define FX_Q16_ONE   ((fx_q16){ 65536 })       /* 1 << 16 */
/** 0.5 */
#define FX_Q16_HALF  ((fx_q16){ 32768 })       /* 1 << 15 */
/** 最大正值 ≈ 32767.99998 */
#define FX_Q16_MAX   ((fx_q16){ INT32_MAX })
/** 最小负值 = -32768.0 */
#define FX_Q16_MIN   ((fx_q16){ INT32_MIN })
#endif

/* ============================================================================
 *  构造与转换
 * ============================================================================ */

/**
 * 从原始 int32_t 值构造。
 * raw 的单位为 1/65536。
 */
static inline fx_q16 fx_q16_from_raw(int32_t raw)
{
    fx_q16 r;
    r.raw = raw;
    return r;
}

/**
 * 从 int 构造。
 * 使用 int64_t 中间结果避免左移溢出。
 */
static inline fx_q16 fx_q16_from_int(int64_t n)
{
    fx_q16 r;
    r.raw = (int32_t)(n << 16);
    return r;
}

/**
 * 从 float 构造。
 * 超出 Q16.16 表示范围的值会被饱和截断到 INT32_MAX / INT32_MIN。
 */
static inline fx_q16 fx_q16_from_float(float f)
{
    float scaled = f * 65536.0f;
    if (scaled != scaled) { fx_q16 r = {0}; return r; }
    fx_q16 r;
    if (scaled >= (float)INT32_MAX) {
        r.raw = INT32_MAX;
    } else if (scaled <= (float)INT32_MIN) {
        r.raw = INT32_MIN;
    } else {
        r.raw = (int32_t)scaled;
    }
    return r;
}

/**
 * 从 double 构造。
 * 超出 Q16.16 表示范围的值会被饱和截断到 INT32_MAX / INT32_MIN。
 */
static inline fx_q16 fx_q16_from_double(double d)
{
    double scaled = d * 65536.0;
    if (scaled != scaled) { fx_q16 r = {0}; return r; }
    fx_q16 r;
    if (scaled >= (double)INT32_MAX) {
        r.raw = INT32_MAX;
    } else if (scaled <= (double)INT32_MIN) {
        r.raw = INT32_MIN;
    } else {
        r.raw = (int32_t)scaled;
    }
    return r;
}

/** 转为 float（可能丢失低位精度）。 */
static inline float fx_q16_to_float(fx_q16 x)
{
    return (float)x.raw / 65536.0f;
}

/** 转为 double（保留全部 32 位精度）。 */
static inline double fx_q16_to_double(fx_q16 x)
{
    return (double)x.raw / 65536.0;
}

/**
 * 转为 int，截断小数部分（向零取整）。
 * 例:  3.75 → 3,  -3.75 → -3
 */
static inline int64_t fx_q16_to_int(fx_q16 x)
{
    return (int64_t)(x.raw / (int32_t)65536);
}

/* ============================================================================
 *  算术运算（不检测溢出，用户保证输入范围）
 * ============================================================================ */

/** 加法: a + b */
static inline fx_q16 fx_q16_add(fx_q16 a, fx_q16 b)
{
    fx_q16 r;
    r.raw = a.raw + b.raw;
    return r;
}

/** 减法: a - b */
static inline fx_q16 fx_q16_sub(fx_q16 a, fx_q16 b)
{
    fx_q16 r;
    r.raw = a.raw - b.raw;
    return r;
}

/**
 * 乘法: a * b
 * 使用 int64_t 中间结果避免 32×32 溢出，再右移 16 位回到 Q16.16 格式。
 * 采用 HALF_UP 舍入：加 0.5 ULP 后截断。
 */
static inline fx_q16 fx_q16_mul(fx_q16 a, fx_q16 b)
{
    fx_q16 r;
    int64_t product = (int64_t)a.raw * b.raw;
    r.raw = (int32_t)((product + (1 << 15)) >> 16);
    return r;
}

/**
 * 除法: a / b
 * 将被除数左移 16 位到 int64_t 中再做整数除法。
 *
 * 除零行为：
 *   - a == 0  → FX_Q16_ZERO
 *   - a >  0  → FX_Q16_MAX
 *   - a <  0  → FX_Q16_MIN
 * FX_DEBUG 模式下同时触发 assert。
 */
static inline fx_q16 fx_q16_div(fx_q16 a, fx_q16 b)
{
#if FX_DEBUG
    assert(b.raw != 0 && "fx_q16_div: division by zero");
#endif

    if (FX_UNLIKELY(b.raw == 0)) {
        if (a.raw == 0) return FX_Q16_ZERO;
        return (a.raw > 0) ? FX_Q16_MAX : FX_Q16_MIN;
    }

    fx_q16 r;
    int64_t dividend = (int64_t)a.raw << 16;
    int32_t offset = (dividend ^ b.raw) >= 0 ? (b.raw / 2) : -(b.raw / 2);
    r.raw = (int32_t)((dividend + offset) / b.raw);
    return r;
}

/**
 * 一元取负: -a（不检测溢出，用户保证输入范围）。
 * 注意：-FX_Q16_MIN 会回绕到 FX_Q16_MIN。
 */
static inline fx_q16 fx_q16_neg(fx_q16 a)
{
    fx_q16 r;
    r.raw = -a.raw;
    return r;
}

/**
 * 一元取负（饱和）: -a
 * 特殊情况：-FX_Q16_MIN 会溢出，饱和到 FX_Q16_MAX。
 */
static inline fx_q16 fx_q16_neg_sat(fx_q16 a)
{
    fx_q16 r;
    if (a.raw == INT32_MIN) {
        r.raw = INT32_MAX;
    } else {
        r.raw = -a.raw;
    }
    return r;
}

/**
 * 绝对值: |a|（不检测溢出，用户保证输入范围）。
 * 注意：|FX_Q16_MIN| 会回绕到 FX_Q16_MIN。
 */
static inline fx_q16 fx_q16_abs(fx_q16 a)
{
    fx_q16 r;
    r.raw = (a.raw < 0) ? -a.raw : a.raw;
    return r;
}

/**
 * 绝对值（饱和）: |a|
 * 特殊情况：|FX_Q16_MIN| 会溢出，饱和到 FX_Q16_MAX。
 */
static inline fx_q16 fx_q16_abs_sat(fx_q16 a)
{
    fx_q16 r;
    if (a.raw == INT32_MIN) {
        r.raw = INT32_MAX;
    } else {
        r.raw = (a.raw < 0) ? -a.raw : a.raw;
    }
    return r;
}

/* ============================================================================
 *  饱和算术（_sat 后缀）
 *
 *  使用 int64_t 中间结果计算，然后饱和截断回 int32_t。
 *  除零行为与普通版本相同。
 * ============================================================================ */

/** 饱和加法: clamp(a + b, MIN, MAX) */
static inline fx_q16 fx_q16_add_sat(fx_q16 a, fx_q16 b)
{
    int64_t result = (int64_t)a.raw + b.raw;
    fx_q16 r;
    if (result > INT32_MAX) {
        r.raw = INT32_MAX;
    } else if (result < INT32_MIN) {
        r.raw = INT32_MIN;
    } else {
        r.raw = (int32_t)result;
    }
    return r;
}

/** 饱和减法: clamp(a - b, MIN, MAX) */
static inline fx_q16 fx_q16_sub_sat(fx_q16 a, fx_q16 b)
{
    int64_t result = (int64_t)a.raw - b.raw;
    fx_q16 r;
    if (result > INT32_MAX) {
        r.raw = INT32_MAX;
    } else if (result < INT32_MIN) {
        r.raw = INT32_MIN;
    } else {
        r.raw = (int32_t)result;
    }
    return r;
}

/** 饱和乘法: clamp((int64_t)a * b >> 16, MIN, MAX)，HALF_UP 舍入 */
static inline fx_q16 fx_q16_mul_sat(fx_q16 a, fx_q16 b)
{
    int64_t result = (((int64_t)a.raw * b.raw) + (1 << 15)) >> 16;
    fx_q16 r;
    if (result > INT32_MAX) {
        r.raw = INT32_MAX;
    } else if (result < INT32_MIN) {
        r.raw = INT32_MIN;
    } else {
        r.raw = (int32_t)result;
    }
    return r;
}

/**
 * 饱和除法: clamp(((int64_t)a << 16) / b, MIN, MAX)
 *
 * 除零行为：
 *   - a == 0  → FX_Q16_ZERO
 *   - a >  0  → FX_Q16_MAX
 *   - a <  0  → FX_Q16_MIN
 * FX_DEBUG 模式下同时触发 assert。
 */
static inline fx_q16 fx_q16_div_sat(fx_q16 a, fx_q16 b)
{
#if FX_DEBUG
    assert(b.raw != 0 && "fx_q16_div_sat: division by zero");
#endif

    if (FX_UNLIKELY(b.raw == 0)) {
        if (a.raw == 0) return FX_Q16_ZERO;
        return (a.raw > 0) ? FX_Q16_MAX : FX_Q16_MIN;
    }

    int64_t dividend = (int64_t)a.raw << 16;
    int32_t offset = (dividend ^ b.raw) >= 0 ? (b.raw / 2) : -(b.raw / 2);
    int64_t result = (dividend + offset) / b.raw;
    fx_q16 r;
    if (result > INT32_MAX) {
        r.raw = INT32_MAX;
    } else if (result < INT32_MIN) {
        r.raw = INT32_MIN;
    } else {
        r.raw = (int32_t)result;
    }
    return r;
}

/* ============================================================================
 *  比较运算、查询函数（由 q_template.h 生成）
 *  min/max/clamp 已在 math_sqrt.h 中定义，此处跳过
 * ============================================================================ */

#undef  FX_Q_NAME
#undef  FX_Q_INT_TYPE
#undef  FX_Q_NO_MIN_MAX_CLAMP
#define FX_Q_NAME    q16
#define FX_Q_INT_TYPE int32_t
#define FX_Q_NO_MIN_MAX_CLAMP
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
static inline int32_t fx_q16_integer_part(fx_q16 a)
{
    return a.raw >> 16;
}

/**
 * 提取小数部分的原始位（无符号，范围 [0, 65535]）。
 * 对于负数，返回二进制补码低 16 位。
 * 例:  3.75  raw = 0x0003C000 → 0xC000 = 49152
 *      -0.25 raw = 0xFFFFC000 → 0xC000 = 49152
 */
static inline int32_t fx_q16_fractional_part(fx_q16 a)
{
    return a.raw & 0xFFFF;
}

/* ============================================================================
 *  取整函数
 *
 *  提供四种取整模式，返回值仍为 Q16.16 格式（小数部分为零）。
 * ============================================================================ */

/**
 * 向下取整（向负无穷方向）。
 * 例:   3.75  →  3.0
 *       -3.75 → -4.0
 *        3.0  →  3.0
 */
static inline fx_q16 fx_q16_floor(fx_q16 x)
{
    fx_q16 r;
    /* 向负无穷取整：直接截断小数部分，对负数已经是 floor 语义 */
    r.raw = (x.raw & ~0xFFFF);
    return r;
}

/**
 * 向上取整（向正无穷方向）。
 * 例:   3.25  →  4.0
 *       -3.25 → -3.0
 *        3.0  →  3.0
 */
static inline fx_q16 fx_q16_ceil(fx_q16 x)
{
    fx_q16 r;
    int32_t base = (x.raw & ~0xFFFF);
    int has_frac = ((x.raw & 0xFFFF) != 0);
    if (has_frac) {
        /* Use int64_t to avoid signed overflow when base is near INT32_MAX */
        int64_t result = (int64_t)base + 65536;
        r.raw = (result > INT32_MAX) ? INT32_MAX : (int32_t)result;
    } else {
        r.raw = base;
    }
    return r;
}

/**
 * 四舍五入到最近整数（半值远离零）。
 * 例:   3.5   →  4.0
 *       -3.5  → -4.0
 *        3.25 →  3.0
 */
static inline fx_q16 fx_q16_round(fx_q16 x)
{
    fx_q16 r;
    if (x.raw >= 0) {
        /* Use int64_t to avoid overflow when x.raw is near INT32_MAX */
        int64_t biased = (int64_t)x.raw + 32768;
        r.raw = (int32_t)(biased & ~0xFFFF);
        /* Overflow check: if biased exceeded INT32_MAX range */
        if (biased > INT32_MAX) {
            r.raw = INT32_MAX & ~0xFFFF;
        }
    } else {
        /* Exact integer: no rounding needed */
        if ((x.raw & 0xFFFF) == 0) return x;
        /* Use int64_t to avoid overflow when x.raw is near INT32_MIN */
        int64_t biased = (int64_t)x.raw - 32768;
        r.raw = (int32_t)(biased & ~0xFFFF);
        /* Truncation toward zero: if there's a fractional part, add 1 integer unit */
        if (biased & 0xFFFF) r.raw += 65536;
    }
    return r;
}

/**
 * 截断向零取整（丢弃小数部分）。
 * 例:   3.75  →  3.0
 *       -3.75 → -3.0
 *        3.0  →  3.0
 */
static inline fx_q16 fx_q16_trunc(fx_q16 x)
{
    fx_q16 r;
    r.raw = (x.raw & ~0xFFFF);
    /* Negative with fractional part: round toward zero (add 1 integer unit) */
    /* Use int64_t to avoid signed overflow when r.raw is near INT32_MIN */
    if (x.raw < 0 && (x.raw & 0xFFFF)) {
        r.raw = (int32_t)((int64_t)r.raw + 65536);
    }
    return r;
}

/* ============================================================================
 *  实用函数
 * ============================================================================ */

