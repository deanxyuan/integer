# Changelog

All notable changes to this project will be documented in this file.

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
