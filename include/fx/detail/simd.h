#pragma once

/**
 * @file simd.h
 * @brief SIMD 检测与辅助宏
 *
 * 包含可用 SIMD 指令集的头文件，并提供对齐辅助宏。
 */

#include "fx/detail/platform.h"

/* 检测可用的 SIMD 指令集并包含对应头文件 */
#if FX_HAS_SSE2
#  include <emmintrin.h>
#endif

#if defined(FX_HAS_SSE41)
#  include <smmintrin.h>
#endif

#if defined(FX_HAS_AVX2)
#  include <immintrin.h>
#endif

#if defined(FX_HAS_NEON)
#  include <arm_neon.h>
#endif

/* 对齐辅助宏 */
#if defined(_MSC_VER)
#  define FX_ALIGN(n) __declspec(align(n))
#elif defined(__GNUC__) || defined(__clang__)
#  define FX_ALIGN(n) __attribute__((aligned(n)))
#else
#  define FX_ALIGN(n)
#endif
