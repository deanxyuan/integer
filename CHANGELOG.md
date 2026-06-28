# Changelog

All notable changes to this project will be documented in this file.

## [0.1.1] - 2026-06-21

### Added

- Decimal N(P,S) fixed-point types: C++ template `fx::decimal<P,S,R>` and C APIs for n9_2, n18_2, n18_4, n18_6, n18_8, n19_2, n19_4, n19_6
- Decimal features: `std::numeric_limits`, `rescale()`, string conversions (from_str/to_str), 6 rounding modes (HALF_UP, HALF_EVEN, HALF_DOWN, TRUNCATE, CEILING, FLOOR)
- Decimal math: `trunc()`, `round()`, `floor()`, `ceil()`
- `std::hash` specialization for `fx::fixed_point<>` and `fx::decimal<>`
- `operator<<` stream output for `fx::fixed_point<>` and `fx::decimal<>`
- `bit_ops.h`: cross-platform clz, ctz, bsr, popcount, ffs (32/64-bit)
- `align.h`: is_pow2, align_up, align_down, bit_ceil, bit_floor, bit_width (C++20-style)
- `std::numeric_limits<fx::fixed_point<>>` and `std::numeric_limits<fx::fx_int128>` specializations
- `fx_int128` extracted to standalone `detail/int128.h`
- MSVC x64 `_umul128` intrinsic for 128-bit multiply
- Endianness detection in platform.h
- SSE4.1 batch multiplication for `fx_q16_mul_array`
- 128-bit random stress tests
- FX_DEBUG overflow assertion mechanism

### Fixed

- `n18_4.h`: fix MAX_RAW from 10^16-1 to 10^18-1 (was 100× range loss due to typo)
- `simd_ops.h`: fix SSE4.1 `fx_q16_mul_array` shuffle masks — wrong element positions on Haswell+
- `math_trig.h`: fix `fx_q16_atan2` OOB read on `fx_atan_table[257]` when `ay == ax`
- `platform.h`: fix 32-bit MSVC SSE2 detection (`defined(_M_IX86_FP) >= 2` → `_M_IX86_FP >= 2`)
- `decimal_template.h`: document `w__udivmod128` precondition `uh < d`, add debug assert
- `decimal_rounding.h`: fix `-INT64_MIN` signed overflow UB in all rounding helpers (add `safe_abs64`)
- `math_trig.h`: fix `fx_q16_cos` / `fx_q16_cos_fast` — modulo 2π reduce before π/2 shift for extreme inputs
- `decimal_template.h`: document correct behavior of negative `from_int` boundary check (C truncation + `<` semantics)
- `decimal.hpp`: fix `std::hash<decimal<19,S,R>>` discarding upper 64 bits on GCC/Clang; use combined hash
- `int128.h`: fix signed left-shift UB in `operator<<` (use unsigned intermediate); document `operator*` -2^127 edge case
- `math_sqrt.h`: fix `fx_q16_lerp` int32_t diff overflow — use int64_t
- `bit_ops.h`: document C/C++ namespace linkage behavior
- `numeric_limits.h`: use `30103LL` to avoid potential int overflow for wide types
- `assert.h`: add `#include "fx/detail/platform.h"` (FX_DEBUG was never defined if assert.h included first); document per-TU handler limitation
- `math_explog.h`: fix software `fx_math_clz32(0)` returning 31 instead of 32
- `n19_*.h`: document GCC/Clang-only requirement (no __int128 on MSVC)
- `simd_dec_ops.h`: document strict-aliasing assumptions in SIMD pointer casts
- `decimal.hpp`: `from_string` use WiderType for int_part accumulator (avoids overflows for P≥10)
- `fx.h`: bump `FX_VERSION_PATCH` to 1
- `CMakeLists.txt`: bump project version to 0.1.1

### Added

- `test_decimal_n18_2_c_api.c`: dedicated C API test for n18_2 (was the only decimal type without one)
- `README.md`: platform notes (n19 MSVC limitation), updated n18_4 range, version badge

## [0.1.0] - 2026-06-20

### Added

- Initial release
- Q1.15 format (`fx_q1_15`) with full arithmetic, conversion, and comparison API
- Q16.16 format (`fx_q16`) with full arithmetic, conversion, comparison, and saturating arithmetic
- Q8.24 format (`fx_q8_24`) with full arithmetic, conversion, and comparison API
- Q32.32 format (`fx_q32_32`) with full arithmetic, conversion, and comparison API
- Q64.64 format (`fx_q64_64`) with full arithmetic, conversion, and comparison API
- C++ template class `fx::fixed_point<BaseType, IntBits, FracBits>` with constexpr support
- C++ type aliases: `fx::q1_15`, `fx::q16`, `fx::q8_24`, `fx::q32_32`
- Saturating arithmetic: `add_sat`, `sub_sat`, `mul_sat`, `div_sat` (C and C++)
- Transcendental math functions: `sqrt`, `sin`, `cos`, `sin_fast`, `cos_fast`, `atan2`, `exp`, `log`, `pow`
- Utility functions: `abs`, `lerp`, `min`, `max`, `clamp`
- SIMD batch operations (SSE2 auto-detection): `add_array`, `mul_array`, `sqrt_array`, `sin_array`, `cos_array`
- C API: `fx.h` umbrella header
- C++ API: `fx.hpp` umbrella header
- CMake integration with `fx::fx` target, install rules, and FetchContent support
- Unit tests for all Q formats, math functions, and SIMD operations
- Cross-platform: Linux, macOS, Windows (GCC, Clang, MSVC)
