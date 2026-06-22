#pragma once

// ============================================================================
//  Compiler detection
// ============================================================================

#if defined(__GNUC__) && !defined(__clang__)
#  define FX_COMPILER_GCC 1
#elif defined(__clang__)
#  define FX_COMPILER_CLANG 1
#elif defined(_MSC_VER)
#  define FX_COMPILER_MSVC 1
#else
#  error "fx: unsupported compiler"
#endif

// ============================================================================
//  Platform detection
// ============================================================================

#if defined(_WIN32) || defined(_WIN64)
#  define FX_PLATFORM_WINDOWS 1
#elif defined(__APPLE__) && defined(__MACH__)
#  define FX_PLATFORM_MACOS 1
#elif defined(__linux__)
#  define FX_PLATFORM_LINUX 1
#else
#  error "fx: unsupported platform"
#endif

// ============================================================================
//  128-bit integer support detection
// ============================================================================

#if defined(FX_COMPILER_GCC) || defined(FX_COMPILER_CLANG)
#  if defined(__SIZEOF_INT128__)
#    define FX_HAS_INT128 1
#  endif
#endif

// ============================================================================
//  MSVC _umul128 intrinsic detection
// ============================================================================

#if defined(FX_COMPILER_MSVC)
#  if defined(_M_X64) || defined(_M_AMD64)
#    define FX_HAS_MSVC_MUL128 1
#  endif
#endif

// ============================================================================
//  SIMD detection
// ============================================================================

/* MSVC 默认启用 SSE2 但不定义 __SSE2__，需要手动检测 */
#if !defined(FX_HAS_SSE2)
#  if defined(__SSE2__)
#    define FX_HAS_SSE2 1
#  elif defined(_MSC_VER) && (defined(_M_AMD64) || defined(_M_X64) || defined(_M_IX86_FP) >= 2)
#    define FX_HAS_SSE2 1
#  endif
#endif

#if defined(__AVX2__)
#  define FX_HAS_AVX2 1
#endif

/* MSVC 不定义 __SSE4_1__，需要手动检测 */
#if !defined(FX_HAS_SSE41)
#  if defined(__SSE4_1__)
#    define FX_HAS_SSE41 1
#  elif defined(FX_COMPILER_MSVC) && defined(_M_SSE) && _M_SSE >= 0x0401
#    define FX_HAS_SSE41 1
#  endif
#endif

#if defined(__ARM_NEON) || defined(__ARM_NEON__)
#  define FX_HAS_NEON 1
#endif

// ============================================================================
//  Endianness detection
// ============================================================================

#if !defined(FX_ENDIAN)
#  if defined(__BYTE_ORDER__) && defined(__ORDER_BIG_ENDIAN__) && defined(__ORDER_LITTLE_ENDIAN__)
#    if __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
#      define FX_ENDIAN_BIG 1
#    else
#      define FX_ENDIAN_LITTLE 1
#    endif
#  elif defined(_WIN32)
     /* Windows is always little-endian */
#    define FX_ENDIAN_LITTLE 1
#  elif defined(__APPLE__)
#    include <machine/endian.h>
#    if BYTE_ORDER == BIG_ENDIAN
#      define FX_ENDIAN_BIG 1
#    else
#      define FX_ENDIAN_LITTLE 1
#    endif
#  else
     /* Default to little-endian */
#    define FX_ENDIAN_LITTLE 1
#  endif
#endif

// ============================================================================
//  Branch prediction hints
// ============================================================================

#if defined(__GNUC__) || defined(__clang__)
#define FX_LIKELY(x)   __builtin_expect(!!(x), 1)
#define FX_UNLIKELY(x) __builtin_expect(!!(x), 0)
#else
#define FX_LIKELY(x)   (x)
#define FX_UNLIKELY(x) (x)
#endif

// ============================================================================
//  User-configurable macros — only define if not already set
// ============================================================================

#if !defined(FX_DEBUG)
#  if !defined(NDEBUG)
#    define FX_DEBUG 1
#  else
#    define FX_DEBUG 0
#  endif
#endif
