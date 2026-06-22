#pragma once

#include <stdint.h>

/**
 * Q1.15 定点数类型
 * - 1 位符号 + 15 位小数
 * - 范围: [-1.0, 0.99997]
 * - 精度: 1/32768 ≈ 3.05e-5
 */
#ifndef FX_Q1_15_DEFINED
#define FX_Q1_15_DEFINED
typedef struct {
    int16_t raw;
} fx_q1_15;
#endif

/**
 * Q16.16 定点数类型
 * - 1 位符号 + 15 位整数 + 16 位小数
 * - 范围: [-32768.0, 32767.99998]
 * - 精度: 1/65536 ≈ 0.0000153
 */
#ifndef FX_Q16_DEFINED
#define FX_Q16_DEFINED
typedef struct {
    int32_t raw;
} fx_q16;
#endif

/**
 * Q8.24 定点数类型
 * - 1 位符号 + 7 位整数 + 24 位小数
 * - 范围: [-128.0, 127.9999999]
 * - 精度: 1/16777216 ≈ 5.96e-8
 */
#ifndef FX_Q8_24_DEFINED
#define FX_Q8_24_DEFINED
typedef struct {
    int32_t raw;
} fx_q8_24;
#endif

/**
 * Q32.32 定点数类型
 * - 1 位符号 + 31 位整数 + 32 位小数
 * - 范围: [-2147483648.0, 2147483647.9999999998]
 * - 精度: 1/4294967296 ≈ 2.33e-10
 */
#ifndef FX_Q32_32_DEFINED
#define FX_Q32_32_DEFINED
typedef struct {
    int64_t raw;
} fx_q32_32;
#endif

/**
 * Q64.64 定点数类型
 * - 1 位符号 + 63 位整数 + 64 位小数
 * - 范围: [-2^63, 2^63)
 * - 精度: 1/2^64 ≈ 5.42e-20
 * - 存储: hi (int64_t, 整数部分含符号) + lo (uint64_t, 小数部分)
 */
#ifndef FX_Q64_64_DEFINED
#define FX_Q64_64_DEFINED
typedef struct {
    int64_t  hi;   /**< 整数部分（含符号位） */
    uint64_t lo;   /**< 小数部分（无符号）   */
} fx_q64_64;
#endif
