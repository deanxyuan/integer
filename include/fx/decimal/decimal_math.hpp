/**
 * @file decimal_math.hpp
 * @brief 十进制定点数数学函数 C++ API
 *
 * 通过 ADL 提供 sqrt 和 lerp，桥接到 decimal 成员函数。
 *
 * 用法：
 *   fx::dec18_4 x = fx::dec18_4::from_double(2.0);
 *   fx::dec18_4 s = fx::sqrt(x);        // 自由函数
 *   fx::dec18_4 s2 = x.sqrt();           // 成员函数
 *   fx::dec18_4 y = fx::lerp(a, b, t);   // 自由函数
 */

#pragma once

#include "fx/decimal/decimal.hpp"

namespace fx {

/**
 * 十进制平方根（自由函数，ADL 可见）。
 */
template <int P, int S, rounding_mode R>
FX_DEC_CONSTEXPR decimal<P, S, R> sqrt(decimal<P, S, R> x)
{
    return x.sqrt();
}

/**
 * 十进制线性插值（自由函数，ADL 可见）。
 */
template <int P, int S, rounding_mode R>
FX_DEC_CONSTEXPR decimal<P, S, R> lerp(decimal<P, S, R> a,
                                         decimal<P, S, R> b,
                                         decimal<P, S, R> t)
{
    return a.lerp(b, t);
}

} // namespace fx
