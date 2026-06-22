/**
 * @file q8_24.h
 * @brief Q8.24 定点数完整 C API
 *
 * Q8.24 格式：1 位符号 + 7 位整数 + 24 位小数
 *   - 范围:   [-128.0, 127.9999999]
 *   - 精度:   1/16777216 ≈ 5.96e-8
 *   - 存储:   单个 int32_t，高 8 位整数（含符号），低 24 位小数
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

#ifndef FX_Q8_24_DEFINED
#define FX_Q8_24_DEFINED
/** Q8.24 定点数：raw 值的单位为 1/16777216 */
typedef struct { int32_t raw; } fx_q8_24;
#endif

/* ============================================================================
 *  常量
 * ============================================================================ */

/* C99 compound literal vs C++ brace initialization */
#ifdef __cplusplus
/** 0.0 */
#define FX_Q8_24_ZERO  (fx_q8_24{ 0 })
/** 1.0 */
#define FX_Q8_24_ONE   (fx_q8_24{ 16777216 })    /* 1 << 24 */
/** 0.5 */
#define FX_Q8_24_HALF  (fx_q8_24{ 8388608 })     /* 1 << 23 */
/** 最大正值 ≈ 127.9999999 */
#define FX_Q8_24_MAX   (fx_q8_24{ INT32_MAX })
/** 最小负值 = -128.0 */
#define FX_Q8_24_MIN   (fx_q8_24{ INT32_MIN })
#else
/** 0.0 */
#define FX_Q8_24_ZERO  ((fx_q8_24){ 0 })
/** 1.0 */
#define FX_Q8_24_ONE   ((fx_q8_24){ 16777216 })    /* 1 << 24 */
/** 0.5 */
#define FX_Q8_24_HALF  ((fx_q8_24){ 8388608 })     /* 1 << 23 */
/** 最大正值 ≈ 127.9999999 */
#define FX_Q8_24_MAX   ((fx_q8_24){ INT32_MAX })
/** 最小负值 = -128.0 */
#define FX_Q8_24_MIN   ((fx_q8_24){ INT32_MIN })
#endif

/* ============================================================================
 *  构造、转换、算术、位操作、取整（由 q_common.h 生成）
 * ============================================================================ */

#undef  FX_Q_NAME
#undef  FX_Q_INT_TYPE
#define FX_Q_NAME       q8_24
#define FX_Q_INT_TYPE   int32_t
#define FX_Q_INT_BITS   32
#define FX_Q_FRAC_BITS  24
#define FX_Q_SCALE      16777216
#define FX_Q_FRAC_MASK  0xFFFFFF
#define FX_Q_INT_MAX    INT32_MAX
#define FX_Q_INT_MIN    INT32_MIN
#define FX_Q_WIDE_TYPE  int64_t
#include "fx/detail/q_common.h"

/* ============================================================================
 *  比较运算、查询、工具函数（由 q_template.h 生成）
 * ============================================================================ */

#undef  FX_Q_NAME
#undef  FX_Q_INT_TYPE
#define FX_Q_NAME    q8_24
#define FX_Q_INT_TYPE int32_t
#include "fx/detail/q_template.h"
