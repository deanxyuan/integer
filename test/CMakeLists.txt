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
