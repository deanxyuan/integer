/**
 * @file bit_ops.h
 * @brief 跨平台位操作基础函数
 *
 * 提供 CLZ、CTZ、BSR、popcount、FFS 等位操作，
 * 自动选择编译器内置函数或回退实现。
 * 所有函数均为 static inline。
 */

#pragma once

#include <stdint.h>

#include "fx/detail/platform.h"

#if defined(FX_COMPILER_MSVC)
#include <intrin.h>
#endif

#ifdef __cplusplus
namespace fx {
/* NOTE: 当通过 fx.hpp (extern "C") 包含时，以下函数获得 C 语言链接，
 * 但保留在 namespace fx 内。C 中包含时则为文件作用域。
 * 由于所有函数均为 static inline（内部链接），不同 TU 间无符号冲突。 */
#endif

/* ============================================================================
 *  clz32 / clz64 — Count Leading Zeros
 *
 *  返回值范围: [0, 32] / [0, 64]
 *  注意: 输入为 0 时行为未定义（与 __builtin_clz 一致）
 * ============================================================================ */

/**
 * 32 位前导零计数。
 *
 * @param x 输入值（非零）
 * @return 最高有效位之前的零的个数，范围 [0, 31]
 * @note x == 0 时结果未定义
 */
static inline int clz32(uint32_t x)
{
#if defined(FX_COMPILER_GCC) || defined(FX_COMPILER_CLANG)
    return __builtin_clz(x);
#elif defined(FX_COMPILER_MSVC)
    unsigned long idx;
    _BitScanReverse(&idx, x);
    return (int)(31 - idx);
#else
    /* 二分查找回退 */
    int n = 0;
    if (x <= 0x0000FFFF) { n += 16; x <<= 16; }
    if (x <= 0x00FFFFFF) { n +=  8; x <<=  8; }
    if (x <= 0x0FFFFFFF) { n +=  4; x <<=  4; }
    if (x <= 0x3FFFFFFF) { n +=  2; x <<=  2; }
    if (x <= 0x7FFFFFFF) { n +=  1; }
    return n;
#endif
}

/**
 * 64 位前导零计数。
 *
 * @param x 输入值（非零）
 * @return 最高有效位之前的零的个数，范围 [0, 63]
 * @note x == 0 时结果未定义
 */
static inline int clz64(uint64_t x)
{
#if defined(FX_COMPILER_GCC) || defined(FX_COMPILER_CLANG)
    return __builtin_clzll(x);
#elif defined(FX_COMPILER_MSVC)
    unsigned long idx;
#if defined(_M_X64) || defined(_M_AMD64)
    _BitScanReverse64(&idx, x);
    return (int)(63 - idx);
#else
    /* 32 位 MSVC 无 _BitScanReverse64 */
    if (_BitScanReverse(&idx, (unsigned long)(x >> 32))) {
        return (int)(31 - idx);
    }
    _BitScanReverse(&idx, (unsigned long)x);
    return (int)(63 - idx);
#endif
#else
    /* 二分查找回退 */
    int n = 0;
    if (x <= 0x00000000FFFFFFFF) { n += 32; x <<= 32; }
    if (x <= 0x0000FFFFFFFFFFFF) { n += 16; x <<= 16; }
    if (x <= 0x00FFFFFFFFFFFFFF) { n +=  8; x <<=  8; }
    if (x <= 0x0FFFFFFFFFFFFFFF) { n +=  4; x <<=  4; }
    if (x <= 0x3FFFFFFFFFFFFFFF) { n +=  2; x <<=  2; }
    if (x <= 0x7FFFFFFFFFFFFFFF) { n +=  1; }
    return n;
#endif
}

/* ============================================================================
 *  ctz32 / ctz64 — Count Trailing Zeros
 *
 *  返回值范围: [0, 32] / [0, 64]
 *  注意: 输入为 0 时行为未定义（与 __builtin_ctz 一致）
 * ============================================================================ */

/**
 * 32 位尾随零计数。
 *
 * @param x 输入值（非零）
 * @return 最低有效位之后的零的个数，范围 [0, 31]
 * @note x == 0 时结果未定义
 */
static inline int ctz32(uint32_t x)
{
#if defined(FX_COMPILER_GCC) || defined(FX_COMPILER_CLANG)
    return __builtin_ctz(x);
#elif defined(FX_COMPILER_MSVC)
    unsigned long idx;
    _BitScanForward(&idx, x);
    return (int)idx;
#else
    /* 二分查找回退 */
    int n = 0;
    if (!(x & 0x0000FFFF)) { n += 16; x >>= 16; }
    if (!(x & 0x000000FF)) { n +=  8; x >>=  8; }
    if (!(x & 0x0000000F)) { n +=  4; x >>=  4; }
    if (!(x & 0x00000003)) { n +=  2; x >>=  2; }
    if (!(x & 0x00000001)) { n +=  1; }
    return n;
#endif
}

/**
 * 64 位尾随零计数。
 *
 * @param x 输入值（非零）
 * @return 最低有效位之后的零的个数，范围 [0, 63]
 * @note x == 0 时结果未定义
 */
static inline int ctz64(uint64_t x)
{
#if defined(FX_COMPILER_GCC) || defined(FX_COMPILER_CLANG)
    return __builtin_ctzll(x);
#elif defined(FX_COMPILER_MSVC)
    unsigned long idx;
#if defined(_M_X64) || defined(_M_AMD64)
    _BitScanForward64(&idx, x);
    return (int)idx;
#else
    /* 32 位 MSVC 无 _BitScanForward64 */
    if (_BitScanForward(&idx, (unsigned long)x)) {
        return (int)idx;
    }
    _BitScanForward(&idx, (unsigned long)(x >> 32));
    return (int)(idx + 32);
#endif
#else
    /* 二分查找回退 */
    int n = 0;
    if (!(x & 0x00000000FFFFFFFF)) { n += 32; x >>= 32; }
    if (!(x & 0x000000000000FFFF)) { n += 16; x >>= 16; }
    if (!(x & 0x00000000000000FF)) { n +=  8; x >>=  8; }
    if (!(x & 0x000000000000000F)) { n +=  4; x >>=  4; }
    if (!(x & 0x0000000000000003)) { n +=  2; x >>=  2; }
    if (!(x & 0x0000000000000001)) { n +=  1; }
    return n;
#endif
}

/* ============================================================================
 *  bsr32 / bsr64 — Bit Scan Reverse
 *
 *  返回最高有效位的位置（从 0 开始）。
 *  输入为 0 时返回 -1。
 * ============================================================================ */

/**
 * 32 位最高有效位位置。
 *
 * @param x 输入值
 * @return 最高有效位索引 [0, 31]，x == 0 时返回 -1
 */
static inline int bsr32(uint32_t x)
{
    if (x == 0) return -1;
    return 31 - clz32(x);
}

/**
 * 64 位最高有效位位置。
 *
 * @param x 输入值
 * @return 最高有效位索引 [0, 63]，x == 0 时返回 -1
 */
static inline int bsr64(uint64_t x)
{
    if (x == 0) return -1;
    return 63 - clz64(x);
}

/* ============================================================================
 *  popcount32 / popcount64 — Population Count
 *
 *  返回值中置位（1）的个数。
 * ============================================================================ */

/**
 * 32 位置位计数。
 *
 * @param x 输入值
 * @return 二进制表示中 1 的个数，范围 [0, 32]
 */
static inline int popcount32(uint32_t x)
{
#if defined(FX_COMPILER_GCC) || defined(FX_COMPILER_CLANG)
    return __builtin_popcount(x);
#elif defined(FX_COMPILER_MSVC)
    return (int)__popcnt(x);
#else
    /* Brian Kernighan 算法 */
    int count = 0;
    while (x) {
        x &= (x - 1);
        count++;
    }
    return count;
#endif
}

/**
 * 64 位置位计数。
 *
 * @param x 输入值
 * @return 二进制表示中 1 的个数，范围 [0, 64]
 */
static inline int popcount64(uint64_t x)
{
#if defined(FX_COMPILER_GCC) || defined(FX_COMPILER_CLANG)
    return __builtin_popcountll(x);
#elif defined(FX_COMPILER_MSVC)
#if defined(_M_X64) || defined(_M_AMD64)
    return (int)__popcnt64(x);
#else
    /* 32 位 MSVC 无 __popcnt64，分解为两个 32 位操作 */
    return (int)(__popcnt((unsigned long)(x & 0xFFFFFFFF)) +
                 __popcnt((unsigned long)(x >> 32)));
#endif
#else
    /* Brian Kernighan 算法 */
    int count = 0;
    while (x) {
        x &= (x - 1);
        count++;
    }
    return count;
#endif
}

/* ============================================================================
 *  ffs32 / ffs64 — Find First Set
 *
 *  返回最低置位位的位置（从 1 开始），与 POSIX ffs 语义一致。
 *  输入为 0 时返回 0。
 * ============================================================================ */

/**
 * 32 位第一个置位位。
 *
 * @param x 输入值
 * @return 最低置位位的索引（从 1 开始），范围 [0, 32]；x == 0 时返回 0
 */
static inline int ffs32(uint32_t x)
{
#if defined(FX_COMPILER_GCC) || defined(FX_COMPILER_CLANG)
    return __builtin_ffs(x);
#else
    if (x == 0) return 0;
    return ctz32(x) + 1;
#endif
}

/**
 * 64 位第一个置位位。
 *
 * @param x 输入值
 * @return 最低置位位的索引（从 1 开始），范围 [0, 64]；x == 0 时返回 0
 */
static inline int ffs64(uint64_t x)
{
#if defined(FX_COMPILER_GCC) || defined(FX_COMPILER_CLANG)
    return __builtin_ffsll(x);
#else
    if (x == 0) return 0;
    return ctz64(x) + 1;
#endif
}

#ifdef __cplusplus
} // namespace fx
#endif
