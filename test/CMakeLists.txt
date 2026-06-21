# SG-1 tests: Q16.16 C API + C++ template

# C test (compiled as C)
add_executable(test_q16_c test_q16.c)
target_link_libraries(test_q16_c PRIVATE fx::fx)
add_test(NAME test_q16_c COMMAND test_q16_c)

# C++ test (compiled as C++)
add_executable(test_q16_cpp test_q16.cpp)
target_link_libraries(test_q16_cpp PRIVATE fx::fx)
add_test(NAME test_q16_cpp COMMAND test_q16_cpp)

# Multi-format tests: Q1.15 / Q8.24 / Q32.32
add_executable(test_formats test_formats.c)
target_link_libraries(test_formats PRIVATE fx::fx)
add_test(NAME test_formats COMMAND test_formats)

# Q64.64 tests
add_executable(test_q64_64 test_q64_64.c)
target_link_libraries(test_q64_64 PRIVATE fx::fx)
add_test(NAME test_q64_64 COMMAND test_q64_64)

# Transcendental function tests (compiled as C)
add_executable(test_math test_math.c)
target_link_libraries(test_math PRIVATE fx::fx)
if(NOT MSVC)
    target_link_libraries(test_math PRIVATE m)
endif()
add_test(NAME test_math COMMAND test_math)

# SIMD batch operations tests (compiled as C)
add_executable(test_simd test_simd.c)
target_link_libraries(test_simd PRIVATE fx::fx)
if(NOT MSVC)
    target_link_libraries(test_simd PRIVATE m)
endif()
add_test(NAME test_simd COMMAND test_simd)

# Alignment / bit manipulation tests (compiled as C++)
add_executable(test_align test_align.cpp)
target_link_libraries(test_align PRIVATE fx::fx)
add_test(NAME test_align COMMAND test_align)

# Bit operations tests (compiled as C++)
add_executable(test_bitops test_bitops.cpp)
target_link_libraries(test_bitops PRIVATE fx::fx)
add_test(NAME test_bitops COMMAND test_bitops)

# std::numeric_limits specialization tests (compiled as C++)
add_executable(test_numeric_limits test_numeric_limits.cpp)
target_link_libraries(test_numeric_limits PRIVATE fx::fx)
add_test(NAME test_numeric_limits COMMAND test_numeric_limits)

# int128 tests (C++, skipped on platforms with native __int128)
add_executable(test_int128 test_int128.cpp)
target_link_libraries(test_int128 PRIVATE fx::fx)
add_test(NAME test_int128 COMMAND test_int128)

# ============================================================================
#  Decimal fixed-point tests
# ============================================================================

# Decimal basic: construction, conversion, comparison, query
add_executable(test_decimal_basic test_decimal_basic.cc)
target_link_libraries(test_decimal_basic PRIVATE fx::fx)
add_test(NAME test_decimal_basic COMMAND test_decimal_basic)

# Decimal arithmetic: +, -, *, /, compound assignment
add_executable(test_decimal_arith test_decimal_arith.cc)
target_link_libraries(test_decimal_arith PRIVATE fx::fx)
add_test(NAME test_decimal_arith COMMAND test_decimal_arith)

# Decimal rounding: all 6 rounding modes on mul/div
add_executable(test_decimal_rounding test_decimal_rounding.cc)
target_link_libraries(test_decimal_rounding PRIVATE fx::fx)
add_test(NAME test_decimal_rounding COMMAND test_decimal_rounding)

# Decimal saturating: *_sat, neg_sat, abs, min/max/clamp
add_executable(test_decimal_sat test_decimal_sat.cc)
target_link_libraries(test_decimal_sat PRIVATE fx::fx)
add_test(NAME test_decimal_sat COMMAND test_decimal_sat)

# Decimal string: from_string / to_string
add_executable(test_decimal_string test_decimal_string.cc)
target_link_libraries(test_decimal_string PRIVATE fx::fx)
add_test(NAME test_decimal_string COMMAND test_decimal_string)

# Decimal numeric_limits specialization
add_executable(test_decimal_numeric_limits test_decimal_numeric_limits.cc)
target_link_libraries(test_decimal_numeric_limits PRIVATE fx::fx)
add_test(NAME test_decimal_numeric_limits COMMAND test_decimal_numeric_limits)

# Decimal C API: n18_2.h (compiled as C)
add_executable(test_decimal_c_api test_decimal_c_api.c)
target_link_libraries(test_decimal_c_api PRIVATE fx::fx)
add_test(NAME test_decimal_c_api COMMAND test_decimal_c_api)

# Decimal C API: n9_2.h (compiled as C)
add_executable(test_decimal_n9_2_c_api test_decimal_n9_2_c_api.c)
target_link_libraries(test_decimal_n9_2_c_api PRIVATE fx::fx)
add_test(NAME test_decimal_n9_2_c_api COMMAND test_decimal_n9_2_c_api)

# Decimal C API: n18_4.h (compiled as C)
add_executable(test_decimal_n18_4_c_api test_decimal_n18_4_c_api.c)
target_link_libraries(test_decimal_n18_4_c_api PRIVATE fx::fx)
add_test(NAME test_decimal_n18_4_c_api COMMAND test_decimal_n18_4_c_api)

# Decimal C API: string conversion (n9_2, n18_2, n18_4) (compiled as C)
add_executable(test_decimal_string_c test_decimal_string_c.c)
target_link_libraries(test_decimal_string_c PRIVATE fx::fx)
add_test(NAME test_decimal_string_c COMMAND test_decimal_string_c)

# Decimal rescale: scale conversion with rounding and saturation
add_executable(test_decimal_rescale test_decimal_rescale.cc)
target_link_libraries(test_decimal_rescale PRIVATE fx::fx)
add_test(NAME test_decimal_rescale COMMAND test_decimal_rescale)

# Decimal C API: n19_2.h (compiled as C, requires __int128)
add_executable(test_decimal_n19_2_c_api test_decimal_n19_2_c_api.c)
target_link_libraries(test_decimal_n19_2_c_api PRIVATE fx::fx)
add_test(NAME test_decimal_n19_2_c_api COMMAND test_decimal_n19_2_c_api)

# Decimal C API: n19_4.h (compiled as C, requires __int128)
add_executable(test_decimal_n19_4_c_api test_decimal_n19_4_c_api.c)
target_link_libraries(test_decimal_n19_4_c_api PRIVATE fx::fx)
add_test(NAME test_decimal_n19_4_c_api COMMAND test_decimal_n19_4_c_api)

# Decimal math functions: round, trunc, floor, ceil (C++)
add_executable(test_decimal_math test_decimal_math.cc)
target_link_libraries(test_decimal_math PRIVATE fx::fx)
add_test(NAME test_decimal_math COMMAND test_decimal_math)

# Decimal C API: n18_6.h (compiled as C)
add_executable(test_decimal_n18_6_c_api test_decimal_n18_6_c_api.c)
target_link_libraries(test_decimal_n18_6_c_api PRIVATE fx::fx)
add_test(NAME test_decimal_n18_6_c_api COMMAND test_decimal_n18_6_c_api)

# Decimal C API: n18_8.h (compiled as C)
add_executable(test_decimal_n18_8_c_api test_decimal_n18_8_c_api.c)
target_link_libraries(test_decimal_n18_8_c_api PRIVATE fx::fx)
add_test(NAME test_decimal_n18_8_c_api COMMAND test_decimal_n18_8_c_api)

# Decimal C API: n19_6.h (compiled as C, requires __int128)
add_executable(test_decimal_n19_6_c_api test_decimal_n19_6_c_api.c)
target_link_libraries(test_decimal_n19_6_c_api PRIVATE fx::fx)
add_test(NAME test_decimal_n19_6_c_api COMMAND test_decimal_n19_6_c_api)

# ============================================================================
#  Hash / Stream / Stress / Debug tests
# ============================================================================

# std::hash<fixed_point> specialization
add_executable(test_hash test_hash.cpp)
target_link_libraries(test_hash PRIVATE fx::fx)
add_test(NAME test_hash COMMAND test_hash)

# std::hash<decimal> specialization
add_executable(test_decimal_hash test_decimal_hash.cc)
target_link_libraries(test_decimal_hash PRIVATE fx::fx)
add_test(NAME test_decimal_hash COMMAND test_decimal_hash)

# operator<< for fixed_point
add_executable(test_stream test_stream.cpp)
target_link_libraries(test_stream PRIVATE fx::fx)
add_test(NAME test_stream COMMAND test_stream)

# operator<< for decimal
add_executable(test_decimal_stream test_decimal_stream.cc)
target_link_libraries(test_decimal_stream PRIVATE fx::fx)
add_test(NAME test_decimal_stream COMMAND test_decimal_stream)

# int128 random stress test (C++, skipped on platforms with native __int128)
add_executable(test_int128_stress test_int128_stress.cpp)
target_link_libraries(test_int128_stress PRIVATE fx::fx)
add_test(NAME test_int128_stress COMMAND test_int128_stress)

# FX_DEBUG overflow assertion mechanism
add_executable(test_debug_assert test_debug_assert.cpp)
target_link_libraries(test_debug_assert PRIVATE fx::fx)
add_test(NAME test_debug_assert COMMAND test_debug_assert)
