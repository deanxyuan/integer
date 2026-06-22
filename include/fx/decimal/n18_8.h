/**
 * @file n18_8.h
 * @brief NUMERIC(18,8) decimal fixed-point C API
 *
 * NUMERIC(18,8) format: 18 digits total, 8 digits after decimal point
 *   - Range:   [-99999999.99999999, 99999999.99999999]
 *   - Precision: 1/100000000 = 0.00000001
 *   - Storage:   single int64_t, value = real * 100000000
 *   - scale_factor = 100000000 (10^8)
 *
 * All functions are static inline, zero-overhead abstractions.
 * Ordinary arithmetic does not check for overflow (caller ensures range);
 * _sat suffixed versions use __int128 intermediate and saturate.
 */

#pragma once

#include <stddef.h>
#include <stdint.h>
#include <limits.h>

#include "fx/detail/platform.h"

#if FX_DEBUG
#  include <assert.h>
#endif

/* Configuration parameters */
#define FX_DEC_NAME         n18_8
#define FX_DEC_SCALE        INT64_C(100000000)
#define FX_DEC_SCALE_DIGITS 8
#define FX_DEC_MAX_RAW      INT64_C(999999999999999999)
#define FX_DEC_MIN_RAW      INT64_C(-999999999999999999)
#define FX_DEC_NEEDS_WIDE   1

#include "fx/detail/decimal_template.h"

/* Backward-compatible constant macros */
#ifndef FX_DEC_N18_8_DEFINED
#define FX_DEC_N18_8_DEFINED
#endif
#define FX_DEC_N18_8_SCALE   INT64_C(100000000)
#define FX_DEC_N18_8_MAX_RAW INT64_C(999999999999999999)
#define FX_DEC_N18_8_MIN_RAW INT64_C(-999999999999999999)
#ifdef __cplusplus
#define FX_DEC_N18_8_ZERO (fx_dec_n18_8{ 0 })
#define FX_DEC_N18_8_ONE  (fx_dec_n18_8{ INT64_C(100000000) })
#define FX_DEC_N18_8_MAX  (fx_dec_n18_8{ INT64_C(999999999999999999) })
#define FX_DEC_N18_8_MIN  (fx_dec_n18_8{ INT64_C(-999999999999999999) })
#else
#define FX_DEC_N18_8_ZERO ((fx_dec_n18_8){ 0 })
#define FX_DEC_N18_8_ONE  ((fx_dec_n18_8){ INT64_C(100000000) })
#define FX_DEC_N18_8_MAX  ((fx_dec_n18_8){ INT64_C(999999999999999999) })
#define FX_DEC_N18_8_MIN  ((fx_dec_n18_8){ INT64_C(-999999999999999999) })
#endif
