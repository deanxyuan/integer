/**
 * @file math.h
 * @brief Q16.16 超越函数 C API
 *
 * 提供 sqrt、sin、cos、atan2 等超越函数，全部 static inline。
 * 使用牛顿迭代（sqrt）和查表+线性插值（三角函数）实现。
 */

#pragma once

#include "q16.h"

#include <stdint.h>

#if defined(FX_COMPILER_MSVC)
#include <intrin.h>
#endif

/* ============================================================================
 *  内部辅助 — CLZ（前导零计数）
 *
 *  用于 log 归一化等场景的 O(1) 位扫描。
 *  与 bit_ops.h 中的 fx::fx_clz32 功能相同，但为 C 兼容版本。
 * ============================================================================ */

/** 32 位前导零计数（输入必须非零）。 */
static inline int fx_math_clz32(uint32_t x)
{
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
 *  sin / cos — 查表 + 线性插值
 *
 *  256 项 sin 表覆盖 [0, π/2]，int16_t 存储 Q1.15 格式（sin * 32767）。
 *  利用对称性处理完整周期：
 *    - [0, π/2]:   直接查表
 *    - [π/2, π]:   sin(x) = sin(π - x)
 *    - [π, 2π]:    sin(x) = -sin(x - π)
 *    - cos(x) = sin(x + π/2)
 * ============================================================================ */

/** sin 查表数据，257 项（含端点），Q1.15 格式，覆盖 [0, π/2] */
static const int16_t fx_sin_table[257] = {
         0,    201,    402,    603,    804,   1005,   1206,   1407,
      1608,   1809,   2009,   2210,   2410,   2611,   2811,   3012,
      3212,   3412,   3612,   3811,   4011,   4210,   4410,   4609,
      4808,   5007,   5205,   5404,   5602,   5800,   5998,   6195,
      6393,   6590,   6786,   6983,   7179,   7375,   7571,   7767,
      7962,   8157,   8351,   8545,   8739,   8933,   9126,   9319,
      9512,   9704,   9896,  10087,  10278,  10469,  10659,  10849,
     11039,  11228,  11417,  11605,  11793,  11980,  12167,  12353,
     12539,  12725,  12910,  13094,  13279,  13462,  13645,  13828,
     14010,  14191,  14372,  14553,  14732,  14912,  15090,  15269,
     15446,  15623,  15800,  15976,  16151,  16325,  16499,  16673,
     16846,  17018,  17189,  17360,  17530,  17700,  17869,  18037,
     18204,  18371,  18537,  18703,  18868,  19032,  19195,  19357,
     19519,  19680,  19841,  20000,  20159,  20317,  20475,  20631,
     20787,  20942,  21096,  21250,  21403,  21554,  21705,  21856,
     22005,  22154,  22301,  22448,  22594,  22739,  22884,  23027,
     23170,  23311,  23452,  23592,  23731,  23870,  24007,  24143,
     24279,  24413,  24547,  24680,  24811,  24942,  25072,  25201,
     25329,  25456,  25582,  25708,  25832,  25955,  26077,  26198,
     26319,  26438,  26556,  26674,  26790,  26905,  27019,  27133,
     27245,  27356,  27466,  27575,  27683,  27790,  27896,  28001,
     28105,  28208,  28310,  28411,  28510,  28609,  28706,  28803,
     28898,  28992,  29085,  29177,  29268,  29358,  29447,  29534,
     29621,  29706,  29791,  29874,  29956,  30037,  30117,  30195,
     30273,  30349,  30424,  30498,  30571,  30643,  30714,  30783,
     30852,  30919,  30985,  31050,  31113,  31176,  31237,  31297,
     31356,  31414,  31470,  31526,  31580,  31633,  31685,  31736,
     31785,  31833,  31880,  31926,  31971,  32014,  32057,  32098,
     32137,  32176,  32213,  32250,  32285,  32318,  32351,  32382,
     32412,  32441,  32469,  32495,  32521,  32545,  32567,  32589,
     32609,  32628,  32646,  32663,  32678,  32692,  32705,  32717,
     32728,  32737,  32745,  32752,  32757,  32761,  32765,  32766,
     32767
};

/**
 * Q16.16 正弦函数。
 *
 * 使用 257 项查表 + 线性插值，覆盖完整周期 [0, 2π]。
 * 利用 sin 的对称性：sin(π - x) = sin(x)，sin(x + π) = -sin(x)。
 *
 * @param x 弧度值（Q16.16）
 * @return sin(x)，Q16.16 格式
 */
static inline fx_q16 fx_q16_sin(fx_q16 x)
{
    /* FX_Q16_PI = 205887 (≈ 3.14159 * 65536) */
    /* FX_Q16_2PI = 411775 */
    const int32_t FX_Q16_PI  = 205887;
    const int32_t FX_Q16_2PI = 411775;

    int32_t raw = x.raw;
    int neg = 0;

    /* 先归一化到 (-2π, 2π) — 避免 INT32_MIN 取负时有符号溢出 UB */
    if (raw >= FX_Q16_2PI || raw <= -FX_Q16_2PI) {
        raw = raw % FX_Q16_2PI;
    }

    /* 归一化到 [0, 2π)；此时 raw ∈ (-2π, 2π)，取负安全 */
    if (raw < 0) {
        raw = -raw;
        neg = 1;
    }

    /* [π, 2π]: sin(x) = -sin(x - π) */
    if (raw >= FX_Q16_PI) {
        raw -= FX_Q16_PI;
        neg = !neg;
    }

    /* 现在 raw ∈ [0, π] */
    /* [π/2, π]: sin(x) = sin(π - x) */
    if (raw > 102943) {  /* 102943 = round(π/2 * 65536) */
        raw = FX_Q16_PI - raw;
    }

    /* 现在 raw ∈ [0, π/2]，raw 范围 [0, 102944] */
    /* 查表：257 项覆盖 [0, π/2]，每项步长 = 102944/256 ≈ 402.125 */
    /* pos = raw * 256，idx = pos / 102944，rem = pos % 102944 */
    int64_t pos = (int64_t)raw * 256;
    int32_t idx = (int32_t)(pos / 102944);
    int32_t rem = (int32_t)(pos - (int64_t)idx * 102944);

    if (idx >= 256) {
        /* sin(π/2) = 1.0 */
        fx_q16 r;
        r.raw = neg ? -65536 : 65536;
        return r;
    }

    /* 线性插值（含舍入） */
    int32_t val = (int32_t)(((int64_t)fx_sin_table[idx] * (102944 - rem) +
                              (int64_t)fx_sin_table[idx + 1] * rem +
                              51472) / 102944);

    /* Q1.15 → Q16.16: 左移 16 位后除以 32767（≈ 2^15） */
    int32_t result = (int32_t)(((int64_t)val << 16) / 32767);

    fx_q16 r;
    r.raw = neg ? -result : result;
    return r;
}

/**
 * Q16.16 余弦函数。
 * cos(x) = sin(x + π/2)
 */
static inline fx_q16 fx_q16_cos(fx_q16 x)
{
    const int32_t FX_Q16_HALF_PI = 102944;  /* round(π/2 * 65536) */
    fx_q16 shifted;
    /* 使用 int64_t 避免 x.raw + HALF_PI 有符号溢出 UB */
    int64_t sum = (int64_t)x.raw + FX_Q16_HALF_PI;
    shifted.raw = (int32_t)(sum > INT32_MAX ? INT32_MAX :
                            sum < INT32_MIN ? INT32_MIN : sum);
    return fx_q16_sin(shifted);
}

/* ============================================================================
 *  atan2 — 查表 + 线性插值
 *
 *  归约到第一象限后，利用八分对称性将 t = min(|x|,|y|) / max(|x|,|y|)
 *  映射到 [0, 1]，然后查 257 项 atan 表。
 * ============================================================================ */

/** atan 查表数据，257 项（含端点），Q1.15 格式，atan(t) * 32767，t ∈ [0, 1] */
static const int16_t fx_atan_table[257] = {
         0,    128,    256,    384,    512,    640,    768,    896,
      1024,   1151,   1279,   1407,   1535,   1663,   1790,   1918,
      2045,   2173,   2300,   2427,   2555,   2682,   2809,   2936,
      3063,   3190,   3317,   3443,   3570,   3696,   3822,   3949,
      4075,   4201,   4327,   4452,   4578,   4703,   4829,   4954,
      5079,   5204,   5328,   5453,   5577,   5702,   5826,   5950,
      6073,   6197,   6320,   6443,   6566,   6689,   6812,   6934,
      7057,   7179,   7301,   7422,   7544,   7665,   7786,   7907,
      8027,   8148,   8268,   8388,   8507,   8627,   8746,   8865,
      8984,   9102,   9220,   9338,   9456,   9574,   9691,   9808,
      9925,  10041,  10157,  10273,  10389,  10504,  10620,  10734,
     10849,  10963,  11077,  11191,  11305,  11418,  11531,  11643,
     11756,  11868,  11980,  12091,  12202,  12313,  12424,  12534,
     12644,  12754,  12863,  12972,  13081,  13190,  13298,  13406,
     13513,  13621,  13728,  13834,  13941,  14047,  14152,  14258,
     14363,  14468,  14572,  14676,  14780,  14884,  14987,  15090,
     15192,  15295,  15396,  15498,  15599,  15700,  15801,  15901,
     16001,  16101,  16200,  16299,  16398,  16496,  16594,  16692,
     16789,  16887,  16983,  17080,  17176,  17272,  17367,  17462,
     17557,  17651,  17746,  17839,  17933,  18026,  18119,  18211,
     18304,  18396,  18487,  18578,  18669,  18760,  18850,  18940,
     19030,  19119,  19208,  19297,  19385,  19473,  19561,  19648,
     19735,  19822,  19908,  19994,  20080,  20166,  20251,  20336,
     20420,  20505,  20589,  20672,  20755,  20838,  20921,  21004,
     21086,  21167,  21249,  21330,  21411,  21491,  21572,  21652,
     21731,  21811,  21890,  21968,  22047,  22125,  22203,  22280,
     22357,  22434,  22511,  22587,  22664,  22739,  22815,  22890,
     22965,  23040,  23114,  23188,  23262,  23335,  23408,  23481,
     23554,  23626,  23698,  23770,  23842,  23913,  23984,  24055,
     24125,  24195,  24265,  24335,  24404,  24473,  24542,  24610,
     24679,  24746,  24814,  24882,  24949,  25016,  25082,  25149,
     25215,  25281,  25347,  25412,  25477,  25542,  25607,  25671,
     25735
};

/**
 * Q16.16 四象限反正切。
 *
 * 使用查表 + 线性插值，覆盖全部四个象限。
 * 通过八分对称性归约到 [0, π/4] 查表区间。
 *
 * @param y y 坐标（Q16.16）
 * @param x x 坐标（Q16.16）
 * @return atan2(y, x)，弧度，Q16.16 格式
 */
static inline fx_q16 fx_q16_atan2(fx_q16 y, fx_q16 x)
{
    const int32_t FX_Q16_PI      = 205887;
    const int32_t FX_Q16_HALF_PI = 102944;

    fx_q16 r;
    int32_t ax, ay;
    int xneg, yneg, swap;
    int32_t idx, frac, raw_atan, val;

    /* 特殊情况 */
    if (x.raw == 0 && y.raw == 0) {
        r.raw = 0;
        return r;
    }
    if (x.raw == 0) {
        r.raw = (y.raw > 0) ? FX_Q16_HALF_PI : -FX_Q16_HALF_PI;
        return r;
    }

    xneg = (x.raw < 0);
    yneg = (y.raw < 0);
    /* 避免 INT32_MIN 取负时有符号溢出 UB；|INT32_MIN| 超出 int32_t 范围，钳位到 INT32_MAX */
    ax = xneg ? ((x.raw == INT32_MIN) ? INT32_MAX : -x.raw) : x.raw;
    ay = yneg ? ((y.raw == INT32_MIN) ? INT32_MAX : -y.raw) : y.raw;

    /* 八分对称：确保 ay <= ax，记录是否交换 */
    swap = 0;
    if (ay > ax) {
        int32_t tmp = ax;
        ax = ay;
        ay = tmp;
        swap = 1;
    }

    /* t = ay / ax，范围 [0, 1]，Q16.16 格式 */
    /* 使用 64 位除法避免精度损失 */
    raw_atan = (int32_t)(((int64_t)ay << 16) / ax);

    /* 查表：idx = raw_atan >> 8，范围 [0, 255] */
    idx  = raw_atan >> 8;
    frac = raw_atan & 0xFF;

    /* 线性插值（含舍入） */
    val = ((256 - frac) * fx_atan_table[idx] + frac * fx_atan_table[idx + 1] + 128) >> 8;

    /* Q1.15 → Q16.16 */
    int32_t angle = (int32_t)(((int64_t)val << 16) / 32767);

    /* 还原交换：atan(a,b) = π/2 - atan(b,a) */
    if (swap) {
        angle = FX_Q16_HALF_PI - angle;
    }

    /* 还原 x 负号：第二、三象限加 π */
    if (xneg) {
        angle = FX_Q16_PI - angle;
    }

    /* 还原 y 负号 */
    if (yneg) {
        angle = -angle;
    }

    r.raw = angle;
    return r;
}

/* ============================================================================
 *  快速近似函数 — Bhaskara I 公式
 *
 *  精度：最大误差 ≈ 0.16%（≈ 0.0016），满足 0.02 容差。
 *  无需查表，仅使用整数算术。
 * ============================================================================ */

/**
 * Q16.16 快速正弦近似。
 *
 * 使用 Bhaskara I 的有理逼近：
 *   sin(x) ≈ 16x(π - x) / (5π² - 4x(π - x))   x ∈ [0, π]
 *
 * @param x 弧度值（Q16.16）
 * @return sin(x) 的近似值，Q16.16 格式
 */
static inline fx_q16 fx_q16_sin_fast(fx_q16 x)
{
    const int32_t FX_Q16_PI  = 205887;
    const int32_t FX_Q16_2PI = 411775;

    int32_t raw = x.raw;
    int neg = 0;

    /* 先归一化到 (-2π, 2π) — 避免 INT32_MIN 取负时有符号溢出 UB */
    if (raw >= FX_Q16_2PI || raw <= -FX_Q16_2PI) { raw = raw % FX_Q16_2PI; }
    /* 归一化到 [0, 2π)；此时 raw ∈ (-2π, 2π)，取负安全 */
    if (raw < 0) { raw = -raw; neg = 1; }

    /* [π, 2π]: -sin(x - π) */
    if (raw >= FX_Q16_PI) { raw -= FX_Q16_PI; neg = !neg; }

    /* raw ∈ [0, π] */
    /* t = raw * (π - raw)，使用无符号中间结果避免溢出 */
    /* 最大值：(π/2)² ≈ 2.467 * 2^32 ≈ 1.06e10 → 需要 int64_t */
    int64_t t = ((int64_t)raw * (FX_Q16_PI - raw)) >> 16;
    /* t ≈ x*(π-x) in Q16.16，最大值 ≈ 162114 */

    /* Bhaskara 公式：sin ≈ 16t / (5π² - 4t) */
    /* 5π² in Q16.16 = (5 * 205887^2) >> 16 ≈ 3234196 */
    int64_t num = t << 4;                                            /* 16t */
    int64_t den = ((int64_t)5 * 205887 * 205887 / 65536) - (t << 2); /* 5π² - 4t */
    if (den == 0) den = 1;

    int32_t result = (int32_t)((num << 16) / den);

    fx_q16 r;
    r.raw = neg ? -result : result;
    return r;
}

/**
 * Q16.16 快速余弦近似。
 * cos(x) = sin(x + π/2)
 */
static inline fx_q16 fx_q16_cos_fast(fx_q16 x)
{
    const int32_t FX_Q16_HALF_PI = 102944;
    fx_q16 shifted;
    /* 使用 int64_t 避免 x.raw + HALF_PI 有符号溢出 UB */
    int64_t sum = (int64_t)x.raw + FX_Q16_HALF_PI;
    shifted.raw = (int32_t)(sum > INT32_MAX ? INT32_MAX :
                            sum < INT32_MIN ? INT32_MIN : sum);
    return fx_q16_sin_fast(shifted);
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
    /* a + (b - a) * t */
    int32_t diff = b.raw - a.raw;
    int64_t prod = ((int64_t)diff * t.raw) >> 16;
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
