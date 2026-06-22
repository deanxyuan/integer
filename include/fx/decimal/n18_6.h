/**
 * @file n18_6.h
 * @brief NUMERIC(18,6) decimal fixed-point C API
 *
 * NUMERIC(18,6) format: 18 digits total, 6 digits after decimal point
 *   - Range:   [-9999999999.999999, 9999999999.999999]
 *   - Precision: 1/1000000 = 0.000001
 *   - Storage:   single int64_t, value = real * 1000000
 *   - scale_factor = 1000000 (10^6)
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
#define FX_DEC_NAME         n18_6
#define FX_DEC_SCALE        INT64_C(1000000)
#define FX_DEC_SCALE_DIGITS 6
#define FX_DEC_MAX_RAW      INT64_C(999999999999999999)
#define FX_DEC_MIN_RAW      INT64_C(-999999999999999999)
#define FX_DEC_NEEDS_WIDE   1

#include "fx/detail/decimal_template.h"

/* Backward-compatible constant macros */
#ifndef FX_DEC_N18_6_DEFINED
#define FX_DEC_N18_6_DEFINED
#endif
#define FX_DEC_N18_6_SCALE   INT64_C(1000000)
#define FX_DEC_N18_6_MAX_RAW INT64_C(999999999999999999)
#define FX_DEC_N18_6_MIN_RAW INT64_C(-999999999999999999)
#ifdef __cplusplus
#define FX_DEC_N18_6_ZERO (fx_dec_n18_6{ 0 })
#define FX_DEC_N18_6_ONE  (fx_dec_n18_6{ INT64_C(1000000) })
#define FX_DEC_N18_6_MAX  (fx_dec_n18_6{ INT64_C(999999999999999999) })
#define FX_DEC_N18_6_MIN  (fx_dec_n18_6{ INT64_C(-999999999999999999) })
#else
#define FX_DEC_N18_6_ZERO ((fx_dec_n18_6){ 0 })
#define FX_DEC_N18_6_ONE  ((fx_dec_n18_6){ INT64_C(1000000) })
#define FX_DEC_N18_6_MAX  ((fx_dec_n18_6){ INT64_C(999999999999999999) })
#define FX_DEC_N18_6_MIN  ((fx_dec_n18_6){ INT64_C(-999999999999999999) })
#endif
