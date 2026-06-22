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

#include "fx/detail/platform.h"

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
 *  构造、转换、算术、位操作、取整（由 q_common.h 生成）
 * ============================================================================ */

#undef  FX_Q_NAME
#undef  FX_Q_INT_TYPE
#define FX_Q_NAME       q1_15
#define FX_Q_INT_TYPE   int16_t
#define FX_Q_INT_BITS   16
#define FX_Q_FRAC_BITS  15
#define FX_Q_SCALE      32768
#define FX_Q_FRAC_MASK  0x7FFF
#define FX_Q_INT_MAX    INT16_MAX
#define FX_Q_INT_MIN    INT16_MIN
#define FX_Q_WIDE_TYPE  int32_t
#include "fx/detail/q_common.h"

/* ============================================================================
 *  比较运算、查询、工具函数（由 q_template.h 生成）
 * ============================================================================ */

#undef  FX_Q_NAME
#undef  FX_Q_INT_TYPE
#define FX_Q_NAME    q1_15
#define FX_Q_INT_TYPE int16_t
#include "fx/detail/q_template.h"
