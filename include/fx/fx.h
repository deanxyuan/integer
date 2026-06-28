#pragma once

/**
 * @file fx.h
 * @brief Integer 定点数库 - C 入口头文件
 *
 * 包含此头文件即可使用完整的 C API。
 */

/* 版本信息 */
#define FX_VERSION_MAJOR 0
#define FX_VERSION_MINOR 1
#define FX_VERSION_PATCH 1

/* 类型定义 */
#include "fx/common/types.h"

/* Q1.15 运算 */
#include "fx/q/q1_15.h"

/* Q16.16 运算 */
#include "fx/q/q16.h"

/* Q8.24 运算 */
#include "fx/q/q8_24.h"

/* Q32.32 运算 */
#include "fx/q/q32_32.h"

/* Q64.64 运算 */
#include "fx/q/q64_64.h"

/* 超越函数 */
#include "fx/math/math.h"

/* 位操作 */
#include "fx/common/bit_ops.h"

/* SIMD 批量运算 */
#include "fx/simd/simd_ops.h"

/* 十进制定点数 */
#include "fx/decimal/n9_2.h"
#include "fx/decimal/n18_2.h"
#include "fx/decimal/n18_4.h"
#include "fx/decimal/n18_6.h"
#include "fx/decimal/n18_8.h"
#include "fx/decimal/n19_2.h"
#include "fx/decimal/n19_4.h"
#include "fx/decimal/n19_6.h"

/* 十进制数学函数 */
#include "fx/decimal/decimal_math.h"
