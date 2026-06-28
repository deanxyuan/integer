/**
 * @file n18_4.h
 * @brief NUMERIC(18,4) decimal fixed-point C API
 *
 * NUMERIC(18,4) format: 18 digits total, 4 digits after decimal point
 *   - Range:   [-99999999999999.9999, 99999999999999.9999]
 *   - Precision: 1/10000 = 0.0001
 *   - Storage:   single int64_t, value = real * 10000
 *   - scale_factor = 10000 (10^4)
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
#define FX_DEC_NAME         n18_4
#define FX_DEC_SCALE        INT64_C(10000)
#define FX_DEC_SCALE_DIGITS 4
#define FX_DEC_MAX_RAW      INT64_C(999999999999999999)
#define FX_DEC_MIN_RAW      INT64_C(-999999999999999999)
#define FX_DEC_NEEDS_WIDE   1

#include "fx/detail/decimal_template.h"

/* Backward-compatible constant macros */
#ifndef FX_DEC_N18_4_DEFINED
#define FX_DEC_N18_4_DEFINED
#endif
#define FX_DEC_N18_4_SCALE   INT64_C(10000)
#define FX_DEC_N18_4_MAX_RAW INT64_C(999999999999999999)
#define FX_DEC_N18_4_MIN_RAW INT64_C(-999999999999999999)
#ifdef __cplusplus
#define FX_DEC_N18_4_ZERO (fx_dec_n18_4{ 0 })
#define FX_DEC_N18_4_ONE  (fx_dec_n18_4{ INT64_C(10000) })
#define FX_DEC_N18_4_MAX  (fx_dec_n18_4{ INT64_C(999999999999999999) })
#define FX_DEC_N18_4_MIN  (fx_dec_n18_4{ INT64_C(-999999999999999999) })
#else
#define FX_DEC_N18_4_ZERO ((fx_dec_n18_4){ 0 })
#define FX_DEC_N18_4_ONE  ((fx_dec_n18_4){ INT64_C(10000) })
#define FX_DEC_N18_4_MAX  ((fx_dec_n18_4){ INT64_C(999999999999999999) })
#define FX_DEC_N18_4_MIN  ((fx_dec_n18_4){ INT64_C(-999999999999999999) })
#endif
