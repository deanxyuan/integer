/**
 * @file n18_2.h
 * @brief NUMERIC(18,2) decimal fixed-point C API
 *
 * NUMERIC(18,2) format: 18 digits total, 2 digits after decimal point
 *   - Range:   [-9999999999999999.99, 9999999999999999.99]
 *   - Precision: 1/100 = 0.01
 *   - Storage:   single int64_t, value = real * 100
 *   - scale_factor = 100 (10^2)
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
#define FX_DEC_NAME         n18_2
#define FX_DEC_SCALE        INT64_C(100)
#define FX_DEC_SCALE_DIGITS 2
#define FX_DEC_MAX_RAW      INT64_C(999999999999999999)
#define FX_DEC_MIN_RAW      INT64_C(-999999999999999999)
#define FX_DEC_NEEDS_WIDE   1

#include "fx/detail/decimal_template.h"

/* Backward-compatible constant macros */
#ifndef FX_DEC_N18_2_DEFINED
#define FX_DEC_N18_2_DEFINED
#endif
#define FX_DEC_N18_2_SCALE   INT64_C(100)
#define FX_DEC_N18_2_MAX_RAW INT64_C(999999999999999999)
#define FX_DEC_N18_2_MIN_RAW INT64_C(-999999999999999999)
#ifdef __cplusplus
#define FX_DEC_N18_2_ZERO (fx_dec_n18_2{ 0 })
#define FX_DEC_N18_2_ONE  (fx_dec_n18_2{ INT64_C(100) })
#define FX_DEC_N18_2_MAX  (fx_dec_n18_2{ INT64_C(999999999999999999) })
#define FX_DEC_N18_2_MIN  (fx_dec_n18_2{ INT64_C(-999999999999999999) })
#else
#define FX_DEC_N18_2_ZERO ((fx_dec_n18_2){ 0 })
#define FX_DEC_N18_2_ONE  ((fx_dec_n18_2){ INT64_C(100) })
#define FX_DEC_N18_2_MAX  ((fx_dec_n18_2){ INT64_C(999999999999999999) })
#define FX_DEC_N18_2_MIN  ((fx_dec_n18_2){ INT64_C(-999999999999999999) })
#endif
