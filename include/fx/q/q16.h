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
 *  构造、转换、算术、位操作、取整（由 q_common.h 生成）
 * ============================================================================ */

#undef  FX_Q_NAME
#undef  FX_Q_INT_TYPE
#define FX_Q_NAME       q16
#define FX_Q_INT_TYPE   int32_t
#define FX_Q_INT_BITS   32
#define FX_Q_FRAC_BITS  16
#define FX_Q_SCALE      65536
#define FX_Q_FRAC_MASK  0xFFFF
#define FX_Q_INT_MAX    INT32_MAX
#define FX_Q_INT_MIN    INT32_MIN
#define FX_Q_WIDE_TYPE  int64_t
#include "fx/detail/q_common.h"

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
