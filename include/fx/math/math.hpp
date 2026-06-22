/**
 * @file math.hpp
 * @brief Integer 定点数库 - 超越函数 C++ API
 *
 * 通过 ADL（Argument-Dependent Lookup）在 namespace fx 中提供
 * sqrt、sin、cos、atan2 等函数，桥接到 C 实现。
 */

#pragma once

#include "fx/q/fixed_point.hpp"

/* 引入 C API 实现 */
#ifdef __cplusplus
extern "C" {
#endif

#include "fx/math/math.h"

#ifdef __cplusplus
}
#endif

namespace fx {

/**
 * 绝对值（constexpr 模板版本）。
 * 对所有 fixed_point 特化通用。
 */
template <typename B, int I, int F>
FX_CONSTEXPR fixed_point<B, I, F> abs(fixed_point<B, I, F> x)
{
    using FP = fixed_point<B, I, F>;
    B raw = x.raw();
    if (raw == std::numeric_limits<B>::min())
        return FP::from_raw(std::numeric_limits<B>::max());
    return FP::from_raw(raw < 0 ? -raw : raw);
}

/**
 * Q16.16 平方根。
 * 桥接到 C 实现 fx_q16_sqrt。
 */
inline q16 sqrt(q16 x)
{
    fx_q16 cx;
    cx.raw = x.raw();
    fx_q16 result = fx_q16_sqrt(cx);
    return q16::from_raw(result.raw);
}

/**
 * Q16.16 正弦函数（查表 + 线性插值）。
 * 桥接到 C 实现 fx_q16_sin。
 */
inline q16 sin(q16 x)
{
    fx_q16 cx;
    cx.raw = x.raw();
    fx_q16 result = fx_q16_sin(cx);
    return q16::from_raw(result.raw);
}

/**
 * Q16.16 余弦函数（查表 + 线性插值）。
 * 桥接到 C 实现 fx_q16_cos。
 */
inline q16 cos(q16 x)
{
    fx_q16 cx;
    cx.raw = x.raw();
    fx_q16 result = fx_q16_cos(cx);
    return q16::from_raw(result.raw);
}

/**
 * Q16.16 四象限反正切。
 * 桥接到 C 实现 fx_q16_atan2。
 */
inline q16 atan2(q16 y, q16 x)
{
    fx_q16 cy, cx;
    cy.raw = y.raw();
    cx.raw = x.raw();
    fx_q16 result = fx_q16_atan2(cy, cx);
    return q16::from_raw(result.raw);
}

/**
 * Q16.16 快速正弦近似（Bhaskara 公式）。
 * 桥接到 C 实现 fx_q16_sin_fast。
 */
inline q16 sin_fast(q16 x)
{
    fx_q16 cx;
    cx.raw = x.raw();
    fx_q16 result = fx_q16_sin_fast(cx);
    return q16::from_raw(result.raw);
}

/**
 * Q16.16 快速余弦近似（Bhaskara 公式）。
 * 桥接到 C 实现 fx_q16_cos_fast。
 */
inline q16 cos_fast(q16 x)
{
    fx_q16 cx;
    cx.raw = x.raw();
    fx_q16 result = fx_q16_cos_fast(cx);
    return q16::from_raw(result.raw);
}

/**
 * Q16.16 指数函数（分段多项式逼近）。
 * 桥接到 C 实现 fx_q16_exp。
 */
inline q16 exp(q16 x)
{
    fx_q16 cx;
    cx.raw = x.raw();
    fx_q16 result = fx_q16_exp(cx);
    return q16::from_raw(result.raw);
}

/**
 * Q16.16 自然对数（分段多项式逼近）。
 * 桥接到 C 实现 fx_q16_log。
 */
inline q16 log(q16 x)
{
    fx_q16 cx;
    cx.raw = x.raw();
    fx_q16 result = fx_q16_log(cx);
    return q16::from_raw(result.raw);
}

/**
 * Q16.16 幂函数。
 * 桥接到 C 实现 fx_q16_pow。
 */
inline q16 pow(q16 base, q16 exponent)
{
    fx_q16 cb, ce;
    cb.raw = base.raw();
    ce.raw = exponent.raw();
    fx_q16 result = fx_q16_pow(cb, ce);
    return q16::from_raw(result.raw);
}

/**
 * Q16.16 线性插值。
 * 桥接到 C 实现 fx_q16_lerp。
 */
inline q16 lerp(q16 a, q16 b, q16 t)
{
    fx_q16 ca, cb, ct;
    ca.raw = a.raw();
    cb.raw = b.raw();
    ct.raw = t.raw();
    fx_q16 result = fx_q16_lerp(ca, cb, ct);
    return q16::from_raw(result.raw);
}

/**
 * Q16.16 最小值。
 * 桥接到 C 实现 fx_q16_min。
 */
inline q16 min(q16 a, q16 b)
{
    fx_q16 ca, cb;
    ca.raw = a.raw();
    cb.raw = b.raw();
    fx_q16 result = fx_q16_min(ca, cb);
    return q16::from_raw(result.raw);
}

/**
 * Q16.16 最大值。
 * 桥接到 C 实现 fx_q16_max。
 */
inline q16 max(q16 a, q16 b)
{
    fx_q16 ca, cb;
    ca.raw = a.raw();
    cb.raw = b.raw();
    fx_q16 result = fx_q16_max(ca, cb);
    return q16::from_raw(result.raw);
}

/**
 * Q16.16 钳位。
 * 桥接到 C 实现 fx_q16_clamp。
 */
inline q16 clamp(q16 x, q16 lo, q16 hi)
{
    fx_q16 cx, clo, chi;
    cx.raw = x.raw();
    clo.raw = lo.raw();
    chi.raw = hi.raw();
    fx_q16 result = fx_q16_clamp(cx, clo, chi);
    return q16::from_raw(result.raw);
}

} // namespace fx
