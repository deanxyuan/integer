/**
 * @file math_sqrt.h
 * @brief Q16.16 平方根与基础数学工具
 *
 * 提供 sqrt（牛顿迭代）、lerp（线性插值）、min/max/clamp 等基础工具函数。
 * 全部 static inline。
 */

#pragma once

#include <stdint.h>

#include "fx/q/q16.h"

/* ============================================================================
 *  sqrt — 整数牛顿迭代
 * ============================================================================ */

/**
 * 64 位无符号整数平方根（牛顿迭代）。
 * 内部辅助函数，用于 Q16.16 sqrt 的核心计算。
 */
static inline uint32_t fx_isqrt_u64(uint64_t n)
{
    if (n == 0) return 0;

    /* 基于位宽计算初始猜测：s ≈ 2^((bit_width + 1) / 2) */
    int bits = 0;
    uint64_t tmp = n;
    while (tmp) { bits++; tmp >>= 1; }
    uint64_t s = (uint64_t)1 << ((bits + 1) / 2);

    /* 牛顿迭代，6 轮足以收敛到 64 位精度 */
    int i;
    for (i = 0; i < 6; i++) {
        s = (s + n / s) / 2;
    }

    /* 修正：牛顿迭代可能偏小 1 */
    if (s * s > n) {
        s--;
    }
    if ((s + 1) * (s + 1) <= n) {
        s++;
    }

    return (uint32_t)s;
}

/**
 * Q16.16 平方根。
 *
 * 算法：将 raw 左移 16 位到 int64_t，对其做整数 sqrt，
 * 结果直接就是 Q16.16 格式。
 *
 * @param x 输入值（Q16.16）
 * @return sqrt(x)，Q16.16 格式
 *         负数返回 FX_Q16_ZERO
 */
static inline fx_q16 fx_q16_sqrt(fx_q16 x)
{
    if (x.raw <= 0) {
        fx_q16 r;
        r.raw = 0;
        return r;
    }

    /* 左移 16 位到 int64_t */
    int64_t n = (int64_t)x.raw << 16;

    /* 整数 sqrt */
    uint32_t s = fx_isqrt_u64((uint64_t)n);

    fx_q16 r;
    r.raw = (int32_t)s;
    return r;
}

/* ============================================================================
 *  lerp — 线性插值
 * ============================================================================ */

/**
 * Q16.16 线性插值。
 *
 * lerp(a, b, t) = a + (b - a) * t
 *
 * @param a 起始值（Q16.16）
 * @param b 结束值（Q16.16）
 * @param t 插值因子（Q16.16），通常在 [0, 1] 范围
 * @return 插值结果，Q16.16 格式
 */
static inline fx_q16 fx_q16_lerp(fx_q16 a, fx_q16 b, fx_q16 t)
{
    /* a + (b - a) * t；使用 int64_t 避免极端值相减溢出 */
    int64_t diff = (int64_t)b.raw - (int64_t)a.raw;
    int64_t prod = (diff * t.raw) >> 16;
    fx_q16 r;
    r.raw = a.raw + (int32_t)prod;
    return r;
}

/* ============================================================================
 *  clamp / min / max
 * ============================================================================ */

/**
 * Q16.16 最小值。
 */
static inline fx_q16 fx_q16_min(fx_q16 a, fx_q16 b)
{
    fx_q16 r;
    r.raw = (a.raw < b.raw) ? a.raw : b.raw;
    return r;
}

/**
 * Q16.16 最大值。
 */
static inline fx_q16 fx_q16_max(fx_q16 a, fx_q16 b)
{
    fx_q16 r;
    r.raw = (a.raw > b.raw) ? a.raw : b.raw;
    return r;
}

/**
 * Q16.16 钳位。
 *
 * clamp(x, lo, hi) = min(max(x, lo), hi)
 *
 * @param x 输入值（Q16.16）
 * @param lo 下界（Q16.16）
 * @param hi 上界（Q16.16）
 * @return 钳位后的值，Q16.16 格式
 */
static inline fx_q16 fx_q16_clamp(fx_q16 x, fx_q16 lo, fx_q16 hi)
{
    fx_q16 r;
    if (x.raw < lo.raw) r.raw = lo.raw;
    else if (x.raw > hi.raw) r.raw = hi.raw;
    else r.raw = x.raw;
    return r;
}
