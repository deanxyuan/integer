/**
 * @file math_explog.h
 * @brief Q16.16 指数与对数函数
 *
 * 提供 exp（分段多项式逼近）、log（归一化+级数展开）、pow（exp(y*log(x)))）。
 * 全部 static inline。
 */

#pragma once

#include <stdint.h>

#include "fx/q/q16.h"

#if defined(FX_COMPILER_MSVC)
#include <intrin.h>
#endif

/* ============================================================================
 *  内部辅助 — CLZ（前导零计数）
 *
 *  用于 log 归一化等场景的 O(1) 位扫描。
 *  与 bit_ops.h 中的 fx::clz32 功能相同，但为 C 兼容版本。
 * ============================================================================ */

/** 32 位前导零计数（输入为 0 时返回 32）。 */
static inline int fx_math_clz32(uint32_t x)
{
    if (x == 0) return 32;
#if defined(FX_COMPILER_GCC) || defined(FX_COMPILER_CLANG)
    return __builtin_clz(x);
#elif defined(FX_COMPILER_MSVC)
    unsigned long idx;
    _BitScanReverse(&idx, x);
    return (int)(31 - idx);
#else
    int n = 0;
    if (x <= 0x0000FFFFu) { n += 16; x <<= 16; }
    if (x <= 0x00FFFFFFu) { n +=  8; x <<=  8; }
    if (x <= 0x0FFFFFFFu) { n +=  4; x <<=  4; }
    if (x <= 0x3FFFFFFFu) { n +=  2; x <<=  2; }
    if (x <= 0x7FFFFFFFu) { n +=  1; }
    return n;
#endif
}

/* ============================================================================
 *  exp — 分段多项式逼近
 *
 *  算法：exp(x) = exp(k) * exp(f)，其中 k = floor(x)，f = x - k ∈ [0, 1)
 *  exp(k) 通过查表（k ∈ [-12, 12]），exp(f) 用 6 阶 minimax 多项式逼近。
 * ============================================================================ */

/** exp 查表：exp(n) for n = 0..12，Q16.16 格式 */
static const int32_t fx_exp_int_table[13] = {
          65536,    /* exp(0)  = 1.0 */
         178145,    /* exp(1)  = 2.71828 */
         484309,    /* exp(2)  = 7.38906 */
        1316534,    /* exp(3)  = 20.0855 */
        3578716,    /* exp(4)  = 54.5982 */
        9726278,    /* exp(5)  = 148.413 */
       26439216,    /* exp(6)  = 403.429 */
       71862864,    /* exp(7)  = 1096.63 */
      195330560,    /* exp(8)  = 2980.96 */
      530916096,    /* exp(9)  = 8103.08 */
     1442651648,    /* exp(10) = 22026.5 (接近 INT32_MAX/2) */
     INT32_MAX,     /* exp(11) = 59874.1 → 饱和 */
     INT32_MAX      /* exp(12) = 162755  → 饱和 */
};

/**
 * Q16.16 指数函数。
 *
 * 使用公式 exp(x) = exp(k) * exp(f)，k = floor(x)，f ∈ [0, 1)。
 * exp(k) 查表，exp(f) 用 6 阶 minimax 多项式逼近。
 *
 * @param x 指数值（Q16.16）
 * @return exp(x)，Q16.16 格式
 *         x > 12 时返回 FX_Q16_MAX，x < -12 时返回 FX_Q16_ZERO
 */
static inline fx_q16 fx_q16_exp(fx_q16 x)
{
    /* 溢出检查 */
    /* x > 12: 12 * 65536 = 786432 */
    if (x.raw > 786432) {
        fx_q16 r;
        r.raw = INT32_MAX;
        return r;
    }
    /* x < -12: -12 * 65536 = -786432 */
    if (x.raw < -786432) {
        fx_q16 r;
        r.raw = 0;
        return r;
    }

    int32_t raw = x.raw;
    int neg = 0;

    /* 处理负数：exp(-x) = 1/exp(x) */
    if (raw < 0) {
        raw = -raw;
        neg = 1;
    }

    /* 分离整数部分和小数部分 */
    int32_t k = raw >> 16;          /* 整数部分 */
    int32_t f = raw & 0xFFFF;       /* 小数部分，[0, 65535] */

    /* exp(f) 的 6 阶 minimax 多项式逼近，f ∈ [0, 1) */
    /* P(f) = 1 + f + f²/2 + f³/6 + f⁴/24 + f⁵/120 + f⁶/720 */
    /* 使用霍纳法则：P = 1 + f*(1 + f*(1/2 + f*(1/6 + f*(1/24 + f*(1/120 + f/720))))) */
    /* 所有系数都是 Q16.16 格式 */
    const int32_t c6 = 91;          /* 1/720 in Q16.16 = 65536/720 ≈ 91 */
    const int32_t c5 = 546;         /* 1/120 in Q16.16 = 65536/120 ≈ 546 */
    const int32_t c4 = 2731;        /* 1/24  in Q16.16 = 65536/24  ≈ 2731 */
    const int32_t c3 = 10923;       /* 1/6   in Q16.16 = 65536/6   ≈ 10923 */
    const int32_t c2 = 32768;       /* 1/2   in Q16.16 = 65536/2   = 32768 */
    const int32_t c1 = 65536;       /* 1     in Q16.16 = 65536     = 65536 */
    const int32_t c0 = 65536;       /* 1     in Q16.16 = 65536     = 65536 */

    /* 霍纳法则计算，使用 Q16.16 乘法 */
    int64_t acc = c6;
    acc = (acc * f) >> 16; acc += c5;
    acc = (acc * f) >> 16; acc += c4;
    acc = (acc * f) >> 16; acc += c3;
    acc = (acc * f) >> 16; acc += c2;
    acc = (acc * f) >> 16; acc += c1;
    int32_t exp_f = (int32_t)((acc * f) >> 16);
    exp_f += c0;  /* 加上常数项 1.0 */

    /* exp(x) = exp(k) * exp(f) */
    if (k == 0) {
        fx_q16 r;
        r.raw = neg ? (int32_t)(((int64_t)65536 << 16) / exp_f) : exp_f;
        return r;
    }

    /* 查表获取 exp(k) */
    int32_t exp_k;
    if (k <= 12) {
        exp_k = fx_exp_int_table[k];
    } else {
        exp_k = INT32_MAX;
    }

    /* 乘法：exp(k) * exp(f)，Q16.16 * Q16.16 → Q16.16 */
    int64_t result = ((int64_t)exp_k * exp_f) >> 16;

    /* 饱和 */
    if (result > INT32_MAX) result = INT32_MAX;

    fx_q16 r;
    if (neg) {
        /* exp(-x) = 1/exp(x) */
        if (result == 0) {
            r.raw = INT32_MAX;  /* 1/0 → +inf */
        } else {
            r.raw = (int32_t)(((int64_t)65536 << 16) / result);
        }
    } else {
        r.raw = (int32_t)result;
    }
    return r;
}

/* ============================================================================
 *  log — 分段多项式逼近
 *
 *  算法：log(x) = k*log(2) + log(m)，其中 x = 2^k * m，m ∈ [1, 2)
 *  log(m) 用多项式逼近（m ∈ [1, 2) 时令 t = (m-1)/(m+1)，
 *  log(m) = 2*(t + t³/3 + t⁵/5 + ...)，收敛快）。
 * ============================================================================ */

/**
 * Q16.16 自然对数。
 *
 * 使用：log(x) = k*log(2) + log(m)，x = 2^k * m，m ∈ [1, 2)。
 * log(m) 通过 t = (m-1)/(m+1) 变换后用多项式逼近。
 *
 * @param x 输入值（Q16.16），必须 > 0
 * @return log(x)，Q16.16 格式
 *         x <= 0 时返回 FX_Q16_MIN（表示 -inf）
 */
static inline fx_q16 fx_q16_log(fx_q16 x)
{
    if (x.raw <= 0) {
        return FX_Q16_MIN;
    }

    /* 将 x 归一化到 [1, 2) 范围，记录指数 k */
    int32_t raw = x.raw;
    int k = 0;

    /* 找到最高有效位位置，确定 k */
    /* x 是 Q16.16，整数部分在高 16 位 */
    /* 我们需要找到最高位，使得 raw = m * 2^k，m ∈ [1, 2) 在 Q16.16 中 */
    /* 即 m.raw ∈ [65536, 131072) */

    /* 归一化到 [1.0, 2.0) 范围，即 raw ∈ [65536, 131071) */
    /* 使用 CLZ O(1) 替代线性循环 */
    if (raw > 0) {
        int msb = 31 - fx_math_clz32((uint32_t)raw);
        /* 目标: msb = 16 (即 raw ∈ [65536, 131071]) */
        int shift = msb - 16;
        if (shift > 0) {
            raw >>= shift;
            k += shift;
        } else if (shift < 0) {
            raw <<= -shift;
            k += shift;  /* shift is negative */
        }
    }

    /* 现在 raw ∈ [65536, 131071]，即 m ∈ [1.0, 1.99998] */
    /* 计算 t = (m - 1) / (m + 1) */
    /* m - 1: raw - 65536 */
    /* m + 1: raw + 65536 */
    int32_t m_minus_1 = raw - 65536;
    int32_t m_plus_1  = raw + 65536;

    /* t = (m-1)/(m+1) in Q16.16 */
    int32_t t = (int32_t)(((int64_t)m_minus_1 << 16) / m_plus_1);

    /* log(m) = 2 * (t + t³/3 + t⁵/5 + t⁷/7 + t⁹/9 + t¹¹/11) */
    /* 使用 t² 作为公共子表达式 */
    int64_t t2 = ((int64_t)t * t) >> 16;  /* t² in Q16.16 */

    /* 级数求和：S = t + t³/3 + t⁵/5 + t⁷/7 + t⁹/9 + t¹¹/11 */
    /* 从高阶项开始反向求和（霍纳风格）以提高精度 */
    /* S = t * (1 + t²*(1/3 + t²*(1/5 + t²*(1/7 + t²*(1/9 + t²/11))))) */
    int64_t acc;

    /* 1/11 in Q16.16 ≈ 5958 */
    acc = 5958;
    /* 1/9  in Q16.16 ≈ 7282 */
    acc = (acc * t2) >> 16; acc += 7282;
    /* 1/7  in Q16.16 ≈ 9362 */
    acc = (acc * t2) >> 16; acc += 9362;
    /* 1/5  in Q16.16 ≈ 13107 */
    acc = (acc * t2) >> 16; acc += 13107;
    /* 1/3  in Q16.16 ≈ 21845 */
    acc = (acc * t2) >> 16; acc += 21845;
    /* 1    in Q16.16 = 65536 */
    acc = (acc * t2) >> 16; acc += 65536;

    /* S = acc * t */
    int64_t S = (acc * t) >> 16;

    /* log(m) = 2 * S */
    int32_t log_m = (int32_t)(S << 1);  /* 2*S */

    /* log(2) in Q16.16 ≈ 45426 (0.69314718 * 65536) */
    const int32_t LOG2 = 45426;

    /* log(x) = k * log(2) + log(m) */
    int64_t result = (int64_t)k * LOG2 + log_m;

    /* 饱和检查 */
    if (result > INT32_MAX) result = INT32_MAX;
    if (result < INT32_MIN) result = INT32_MIN;

    fx_q16 r;
    r.raw = (int32_t)result;
    return r;
}

/* ============================================================================
 *  pow — exp(y * log(x))
 * ============================================================================ */

/**
 * Q16.16 幂函数。
 *
 * 实现：pow(base, exp) = fx_q16_exp(fx_q16_mul(exp, fx_q16_log(base)))
 *
 * @param base 底数（Q16.16）
 * @param exponent 指数（Q16.16）
 * @return pow(base, exponent)，Q16.16 格式
 */
static inline fx_q16 fx_q16_pow(fx_q16 base, fx_q16 exponent)
{
    /* 特殊情况 */
    if (exponent.raw == 0) {
        /* 任何数的 0 次方 = 1（包括 0^0 = 1，按惯例） */
        return FX_Q16_ONE;
    }
    if (base.raw == 0) {
        /* 0 的正数次方 = 0，0 的负数次方 = +inf（返回 MAX） */
        fx_q16 r;
        r.raw = (exponent.raw > 0) ? 0 : INT32_MAX;
        return r;
    }
    if (base.raw < 0) {
        /* 负数的非整数次方未定义，返回 0 表示错误 */
        /* 简化处理：仅支持整数指数 */
        int32_t exp_int = exponent.raw >> 16;
        int32_t exp_frac = exponent.raw & 0xFFFF;
        if (exp_frac == 0) {
            /* 整数指数 */
            fx_q16 abs_base;
            /* 避免 INT32_MIN 取负时有符号溢出 UB；|INT32_MIN| 超出范围，钳位到 INT32_MAX */
            abs_base.raw = (base.raw == INT32_MIN) ? INT32_MAX : -base.raw;
            /* 用 |exponent| 计算，避免负指数时走 log/exp 路径出错 */
            fx_q16 abs_exponent;
            abs_exponent.raw = (exponent.raw < 0) ? -exponent.raw : exponent.raw;
            fx_q16 result = fx_q16_pow(abs_base, abs_exponent);
            /* 负指数: result = 1/result */
            if (exponent.raw < 0) {
                result = fx_q16_div(FX_Q16_ONE, result);
            }
            /* 奇数次方取负 */
            if (exp_int & 1) {
                result.raw = -result.raw;
            }
            return result;
        }
        /* 非整数指数，返回 0 */
        fx_q16 r;
        r.raw = 0;
        return r;
    }

    /* 正常情况：base > 0 */
    fx_q16 log_base = fx_q16_log(base);
    fx_q16 y_log   = fx_q16_mul(exponent, log_base);
    return fx_q16_exp(y_log);
}
