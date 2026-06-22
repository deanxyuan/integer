# integer — High-Performance Fixed-Point Math Library

Header-only C/C++ library for deterministic fixed-point arithmetic.

## Features

- **Multiple Q formats**: Q1.15, Q16.16, Q8.24, Q32.32, Q64.64
- **Generic C++ template**: `fx::fixed_point<BaseType, IntBits, FracBits>`
- **Complete math library**: sqrt, sin, cos, atan2, exp, log, pow
- **Saturating arithmetic**: optional overflow clamping
- **SIMD batch operations**: SSE2/AVX2/NEON auto-detection
- **Zero dependencies**: header-only, C99/C++14 compatible
- **Cross-platform**: Linux, macOS, Windows (GCC, Clang, MSVC)

## Quick Start

### C

```c
#include "fx/fx.h"

fx_q16 a = fx_q16_from_float(3.14f);
fx_q16 b = fx_q16_from_float(2.0f);
fx_q16 c = fx_q16_mul(a, b);
printf("result: %f\n", fx_q16_to_float(c));
```

### C++

```cpp
#include "fx/fx.hpp"

fx::q16 a = fx::q16::from_float(3.14f);
fx::q16 b = fx::q16::from_float(2.0f);
fx::q16 c = a * b;
std::cout << c.to_float() << std::endl;
```

## Integration

### CMake (subdirectory)

```cmake
add_subdirectory(integer)
target_link_libraries(my_app PRIVATE fx::fx)
```

### CMake (FetchContent)

```cmake
include(FetchContent)
FetchContent_Declare(fx
    GIT_REPOSITORY https://github.com/user/integer.git
    GIT_TAG v1.0.0
)
FetchContent_MakeAvailable(fx)
```

### Direct copy

Copy `include/fx/` into your project and add to include path.

## API Reference

### C Types

| Type | Format | Range | Precision |
|------|--------|-------|-----------|
| `fx_q1_15` | Q1.15 | [-1, 1) | 3.05e-5 |
| `fx_q16` | Q16.16 | [-32768, 32768) | 1.53e-5 |
| `fx_q8_24` | Q8.24 | [-128, 128) | 5.96e-8 |
| `fx_q32_32` | Q32.32 | [-2^31, 2^31) | 2.33e-10 |
| `fx_q64_64` | Q64.64 | [-2^63, 2^63) | 5.42e-20 |

### C++ Aliases

`fx::q1_15`, `fx::q16`, `fx::q8_24`, `fx::q32_32`

> Note: `fx_q64_64` uses a custom 128-bit struct (hi+lo) and is C-only.

### Decimal Types (C)

| Type | Format | Range | Precision |
|------|--------|-------|-----------|
| `fx_dec_n9_2` | NUMERIC(9,2) | ±9999999.99 | 0.01 |
| `fx_dec_n18_2` | NUMERIC(18,2) | ±9999999999999999.99 | 0.01 |
| `fx_dec_n18_4` | NUMERIC(18,4) | ±9999999999999.9999 | 0.0001 |
| `fx_dec_n18_6` | NUMERIC(18,6) | ±999999999999.999999 | 0.000001 |
| `fx_dec_n18_8` | NUMERIC(18,8) | ±9999999999.99999999 | 0.00000001 |
| `fx_dec_n19_2` | NUMERIC(19,2) | ±10^17-0.01 | 0.01 |
| `fx_dec_n19_4` | NUMERIC(19,4) | ±10^15-0.0001 | 0.0001 |
| `fx_dec_n19_6` | NUMERIC(19,6) | ±10^13-0.000001 | 0.000001 |

### Decimal Types (C++)

`fx::decimal<Precision, Scale, Round>` template with predefined aliases:
`fx::dec9_2`, `fx::dec18_2`, `fx::dec18_4`, `fx::dec18_6`, `fx::dec18_8`,
`fx::dec19_2`, `fx::dec19_4`, `fx::dec19_6`.

Rounding modes: `fx::rounding_mode::HALF_UP` (default), `HALF_EVEN`, `HALF_DOWN`, `TRUNCATE`, `CEILING`, `FLOOR`.

### Math Functions

`sqrt`, `sin`, `cos`, `atan2`, `exp`, `log`, `pow`, `abs`, `lerp`, `min`, `max`, `clamp`

### Saturating Arithmetic

C: `fx_q16_add_sat`, `fx_q16_sub_sat`, `fx_q16_mul_sat`, `fx_q16_div_sat`

C++: `a.add_sat(b)`, `a.sub_sat(b)`, `a.mul_sat(b)`, `a.div_sat(b)`

### SIMD Batch Operations

`fx_q16_add_array`, `fx_q16_mul_array`, `fx_q16_sqrt_array`, `fx_q16_sin_array`, `fx_q16_cos_array`

## Building Tests

```bash
cmake -B build -DBUILD_TESTS=ON
cmake --build build
ctest --test-dir build
```

## Building Examples

```bash
cmake -B build -DBUILD_EXAMPLES=ON
cmake --build build
```

## Compatibility

| Standard | Status |
|----------|--------|
| C99 | Minimum required (C API) |
| C++14 | Minimum required (C++ API, full constexpr support) |
| C++11 | Compiles but constexpr degrades to inline (set `cxx_std_11` in CMake if needed) |

> **Note**: The C++ API uses `constexpr` on most member functions and helpers.
> On C++14+ these evaluate at compile time. On C++11 they compile as ordinary
> `inline` functions — fully functional, but without compile-time evaluation.

## License

BSD 3-Clause
