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

- `fx::sub_array` wrapper added to simd.hpp (was missing despite C function existing)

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
