#pragma once

/**
 * @file fx.hpp
 * @brief Integer 定点数库 - C++ 入口头文件
 *
 * 包含此头文件即可使用完整的 C++ API，同时可通过 fx 命名空间访问 C API。
 */

/* 引入 C API（使用 extern "C" 链接） */
#ifdef __cplusplus
extern "C" {
#endif

#include "fx/fx.h"

#ifdef __cplusplus
}
#endif

/* C++ 定点数模板类 */
#include "fx/q/fixed_point.hpp"

/* 超越函数 C++ API */
#include "fx/math/math.hpp"

/* SIMD 批量运算 C++ API */
#include "fx/simd/simd.hpp"

/* 十进制定点数 C++ 模板 */
#include "fx/decimal/decimal.hpp"
