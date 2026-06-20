/**
 * @file q1_15.h
 * @brief Q1.15 定点数完整 C API
 *
 * Q1.15 格式：1 位符号 + 15 位小数
 *   - 范围:   [-1.0, 0.99997]
 *   - 精度:   1/32768 ≈ 3.05e-5
 *   - 存储:   单个 int16_t，高 1 位符号，低 15 位小数
 *
 * 所有函数均为 static inline，零开销抽象。
 * 普通算术不检测溢出（用户自行保证输入范围）；
 * 带 _sat 后缀的版本使用 int32_t 中间结果并做饱和截断。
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

#ifndef FX_Q1_15_DEFINED
#define FX_Q1_15_DEFINED
/** Q1.15 定点数：raw 值的单位为 1/32768 */
typedef struct { int16_t raw; } fx_q1_15;
#endif

/* ============================================================================
 *  常量
 * ============================================================================ */

/* C99 compound literal vs C++ brace initialization */
#ifdef __cplusplus
/** 0.0 */
#define FX_Q1_15_ZERO  (fx_q1_15{ 0 })
/** 1.0 — 注意：Q1.15 无法精确表示 +1.0，此值为 0x7FFF ≈ 0.99997 */
#define FX_Q1_15_ONE   (fx_q1_15{ 32767 })      /* INT16_MAX ≈ 0.99997 */
/** 0.5 */
#define FX_Q1_15_HALF  (fx_q1_15{ 16384 })      /* 1 << 14 */
/** 最大正值 ≈ 0.99997 */
#define FX_Q1_15_MAX   (fx_q1_15{ INT16_MAX })
/** 最小负值 = -1.0 */
#define FX_Q1_15_MIN   (fx_q1_15{ INT16_MIN })
#else
/** 0.0 */
#define FX_Q1_15_ZERO  ((fx_q1_15){ 0 })
/** 1.0 — 注意：Q1.15 无法精确表示 +1.0，此值为 0x7FFF ≈ 0.99997 */
#define FX_Q1_15_ONE   ((fx_q1_15){ 32767 })      /* INT16_MAX ≈ 0.99997 */
/** 0.5 */
#define FX_Q1_15_HALF  ((fx_q1_15){ 16384 })      /* 1 << 14 */
/** 最大正值 ≈ 0.99997 */
#define FX_Q1_15_MAX   ((fx_q1_15){ INT16_MAX })
/** 最小负值 = -1.0 */
#define FX_Q1_15_MIN   ((fx_q1_15){ INT16_MIN })
#endif

/* ============================================================================
 *  构造与转换
 * ============================================================================ */

/**
 * 从原始 int16_t 值构造。
 * raw 的单位为 1/32768。
 */
static inline fx_q1_15 fx_q1_15_from_raw(int16_t raw)
{
    fx_q1_15 r;
    r.raw = raw;
    return r;
}

/**
 * 从 int 构造。
 * 使用 int32_t 中间结果避免左移溢出。
 */
static inline fx_q1_15 fx_q1_15_from_int(int n)
{
    fx_q1_15 r;
    r.raw = (int16_t)((int32_t)n << 15);
    return r;
}

/**
 * 从 float 构造。
 * 超出 Q1.15 表示范围的值会被饱和截断到 INT16_MAX / INT16_MIN。
 */
static inline fx_q1_15 fx_q1_15_from_float(float f)
{
    float scaled = f * 32768.0f;
    fx_q1_15 r;
    if (scaled >= (float)INT16_MAX) {
        r.raw = INT16_MAX;
    } else if (scaled <= (float)INT16_MIN) {
        r.raw = INT16_MIN;
    } else {
        r.raw = (int16_t)scaled;
    }
    return r;
}

/**
 * 从 double 构造。
 * 超出 Q1.15 表示范围的值会被饱和截断到 INT16_MAX / INT16_MIN。
 */
static inline fx_q1_15 fx_q1_15_from_double(double d)
{
    double scaled = d * 32768.0;
    fx_q1_15 r;
    if (scaled >= (double)INT16_MAX) {
        r.raw = INT16_MAX;
    } else if (scaled <= (double)INT16_MIN) {
        r.raw = INT16_MIN;
    } else {
        r.raw = (int16_t)scaled;
    }
    return r;
}

/** 转为 float（可能丢失低位精度）。 */
static inline float fx_q1_15_to_float(fx_q1_15 x)
{
    return (float)x.raw / 32768.0f;
}

/** 转为 double（保留全部 16 位精度）。 */
static inline double fx_q1_15_to_double(fx_q1_15 x)
{
    return (double)x.raw / 32768.0;
}

/**
 * 转为 int，截断小数部分（向零取整）。
 * 例:  0.75 → 0,  -0.75 → 0
 */
static inline int fx_q1_15_to_int(fx_q1_15 x)
{
    return (int)(x.raw / (int16_t)32768);
}

/* ============================================================================
 *  算术运算（不检测溢出，用户保证输入范围）
 * ============================================================================ */

/** 加法: a + b */
static inline fx_q1_15 fx_q1_15_add(fx_q1_15 a, fx_q1_15 b)
{
    fx_q1_15 r;
    r.raw = (int16_t)(a.raw + b.raw);
    return r;
}

/** 减法: a - b */
static inline fx_q1_15 fx_q1_15_sub(fx_q1_15 a, fx_q1_15 b)
{
    fx_q1_15 r;
    r.raw = (int16_t)(a.raw - b.raw);
    return r;
}

/**
 * 乘法: a * b
 * 使用 int32_t 中间结果避免 16×16 溢出，再右移 15 位回到 Q1.15 格式。
 */
static inline fx_q1_15 fx_q1_15_mul(fx_q1_15 a, fx_q1_15 b)
{
    fx_q1_15 r;
    r.raw = (int16_t)(((int32_t)a.raw * b.raw) >> 15);
    return r;
}

/**
 * 除法: a / b
 * 将被除数左移 15 位到 int32_t 中再做整数除法。
 *
 * 除零行为：
 *   - a == 0  → FX_Q1_15_ZERO
 *   - a >  0  → FX_Q1_15_MAX
 *   - a <  0  → FX_Q1_15_MIN
 * FX_DEBUG 模式下同时触发 assert。
 */
static inline fx_q1_15 fx_q1_15_div(fx_q1_15 a, fx_q1_15 b)
{
#if FX_DEBUG
    assert(b.raw != 0 && "fx_q1_15_div: division by zero");
#endif

    if (b.raw == 0) {
        if (a.raw == 0) return FX_Q1_15_ZERO;
        return (a.raw > 0) ? FX_Q1_15_MAX : FX_Q1_15_MIN;
    }

    fx_q1_15 r;
    r.raw = (int16_t)(((int32_t)a.raw << 15) / b.raw);
    return r;
}

/**
 * 一元取负: -a
 * 特殊情况：-FX_Q1_15_MIN 会溢出，饱和到 FX_Q1_15_MAX。
 */
static inline fx_q1_15 fx_q1_15_neg(fx_q1_15 a)
{
    fx_q1_15 r;
    if (a.raw == INT16_MIN) {
        r.raw = INT16_MAX;
    } else {
        r.raw = (int16_t)(-a.raw);
    }
    return r;
}

/**
 * 绝对值: |a|
 * 特殊情况：|FX_Q1_15_MIN| 会溢出，饱和到 FX_Q1_15_MAX。
 */
static inline fx_q1_15 fx_q1_15_abs(fx_q1_15 a)
{
    fx_q1_15 r;
    if (a.raw == INT16_MIN) {
        r.raw = INT16_MAX;
    } else {
        r.raw = (a.raw < 0) ? (int16_t)(-a.raw) : a.raw;
    }
    return r;
}

/* ============================================================================
 *  饱和算术（_sat 后缀）
 *
 *  使用 int32_t 中间结果计算，然后饱和截断回 int16_t。
 *  除零行为与普通版本相同。
 * ============================================================================ */

/** 饱和加法: clamp(a + b, MIN, MAX) */
static inline fx_q1_15 fx_q1_15_add_sat(fx_q1_15 a, fx_q1_15 b)
{
    int32_t result = (int32_t)a.raw + b.raw;
    fx_q1_15 r;
    if (result > INT16_MAX) {
        r.raw = INT16_MAX;
    } else if (result < INT16_MIN) {
        r.raw = INT16_MIN;
    } else {
        r.raw = (int16_t)result;
    }
    return r;
}

/** 饱和减法: clamp(a - b, MIN, MAX) */
static inline fx_q1_15 fx_q1_15_sub_sat(fx_q1_15 a, fx_q1_15 b)
{
    int32_t result = (int32_t)a.raw - b.raw;
    fx_q1_15 r;
    if (result > INT16_MAX) {
        r.raw = INT16_MAX;
    } else if (result < INT16_MIN) {
        r.raw = INT16_MIN;
    } else {
        r.raw = (int16_t)result;
    }
    return r;
}

/** 饱和乘法: clamp((int32_t)a * b >> 15, MIN, MAX) */
static inline fx_q1_15 fx_q1_15_mul_sat(fx_q1_15 a, fx_q1_15 b)
{
    int32_t result = ((int32_t)a.raw * b.raw) >> 15;
    fx_q1_15 r;
    if (result > INT16_MAX) {
        r.raw = INT16_MAX;
    } else if (result < INT16_MIN) {
        r.raw = INT16_MIN;
    } else {
        r.raw = (int16_t)result;
    }
    return r;
}

/**
 * 饱和除法: clamp(((int32_t)a << 15) / b, MIN, MAX)
 *
 * 除零行为：
 *   - a == 0  → FX_Q1_15_ZERO
 *   - a >  0  → FX_Q1_15_MAX
 *   - a <  0  → FX_Q1_15_MIN
 * FX_DEBUG 模式下同时触发 assert。
 */
static inline fx_q1_15 fx_q1_15_div_sat(fx_q1_15 a, fx_q1_15 b)
{
#if FX_DEBUG
    assert(b.raw != 0 && "fx_q1_15_div_sat: division by zero");
#endif

    if (b.raw == 0) {
        if (a.raw == 0) return FX_Q1_15_ZERO;
        return (a.raw > 0) ? FX_Q1_15_MAX : FX_Q1_15_MIN;
    }

    int32_t result = ((int32_t)a.raw << 15) / b.raw;
    fx_q1_15 r;
    if (result > INT16_MAX) {
        r.raw = INT16_MAX;
    } else if (result < INT16_MIN) {
        r.raw = INT16_MIN;
    } else {
        r.raw = (int16_t)result;
    }
    return r;
}

/* ============================================================================
 *  比较运算
 *
 *  直接比较 raw 值即可：int16_t 的有序性与 Q1.15 的有序性一致。
 * ============================================================================ */

/** a == b */
static inline int fx_q1_15_eq(fx_q1_15 a, fx_q1_15 b)
{
    return a.raw == b.raw;
}

/** a != b */
static inline int fx_q1_15_ne(fx_q1_15 a, fx_q1_15 b)
{
    return a.raw != b.raw;
}

/** a < b */
static inline int fx_q1_15_lt(fx_q1_15 a, fx_q1_15 b)
{
    return a.raw < b.raw;
}

/** a <= b */
static inline int fx_q1_15_le(fx_q1_15 a, fx_q1_15 b)
{
    return a.raw <= b.raw;
}

/** a > b */
static inline int fx_q1_15_gt(fx_q1_15 a, fx_q1_15 b)
{
    return a.raw > b.raw;
}

/** a >= b */
static inline int fx_q1_15_ge(fx_q1_15 a, fx_q1_15 b)
{
    return a.raw >= b.raw;
}

/**
 * 三路比较: a <=> b
 * 返回值: -1 (a < b), 0 (a == b), 1 (a > b)
 */
static inline int fx_q1_15_cmp(fx_q1_15 a, fx_q1_15 b)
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
 * 例:  0.75  →  0
 *      -0.75 → -1  （算术右移 = floor）
 */
static inline int16_t fx_q1_15_integer_part(fx_q1_15 a)
{
    return (int16_t)(a.raw >> 15);
}

/**
 * 提取小数部分的原始位（无符号，范围 [0, 32767]）。
 * 对于负数，返回二进制补码低 15 位。
 * 例:  0.75  raw = 0x6000 → 0x6000 = 24576
 *      -0.25 raw = 0xE000 → 0x6000 = 24576
 */
static inline int16_t fx_q1_15_fractional_part(fx_q1_15 a)
{
    return (int16_t)(a.raw & 0x7FFF);
}
