# SG-1 tests: Q16.16 C API + C++ template

# ---------------------------------------------------------------------------
#  Helper: register a unit test with minimal boilerplate
#
#  fx_add_test(<name> SOURCES <src> [LIBS <lib> ...])
#
#  Examples:
#    fx_add_test(test_q16_c    SOURCES test_q16.c)
#    fx_add_test(test_math     SOURCES test_math.c LIBS m)
# ---------------------------------------------------------------------------
function(fx_add_test name)
    cmake_parse_arguments(ARG "" "" "SOURCES;LIBS" ${ARGN})
    add_executable(${name} ${ARG_SOURCES})
    target_link_libraries(${name} PRIVATE fx::fx ${ARG_LIBS})
    add_test(NAME ${name} COMMAND ${name})
endfunction()

# Platform-specific math library (not needed on MSVC)
set(_fx_math_lib "")
if(NOT MSVC)
    set(_fx_math_lib m)
endif()

# ---------------------------------------------------------------------------
#  Q16.16 tests
# ---------------------------------------------------------------------------
fx_add_test(test_q16_c             SOURCES test_q16.c)
fx_add_test(test_q16_cpp           SOURCES test_q16.cpp)

# ---------------------------------------------------------------------------
#  Multi-format / Q64.64 tests
# ---------------------------------------------------------------------------
fx_add_test(test_formats           SOURCES test_formats.c)
fx_add_test(test_q64_64            SOURCES test_q64_64.c)

# ---------------------------------------------------------------------------
#  Transcendental / SIMD / Alignment / Bit-ops tests
# ---------------------------------------------------------------------------
fx_add_test(test_math              SOURCES test_math.c              LIBS ${_fx_math_lib})
fx_add_test(test_simd              SOURCES test_simd.c              LIBS ${_fx_math_lib})
fx_add_test(test_align             SOURCES test_align.cpp)
fx_add_test(test_bitops            SOURCES test_bitops.cpp)
fx_add_test(test_numeric_limits    SOURCES test_numeric_limits.cpp)
fx_add_test(test_int128            SOURCES test_int128.cpp)

# ---------------------------------------------------------------------------
#  Decimal fixed-point tests
# ---------------------------------------------------------------------------
fx_add_test(test_decimal_basic          SOURCES test_decimal_basic.cc)
fx_add_test(test_decimal_arith          SOURCES test_decimal_arith.cc)
fx_add_test(test_decimal_rounding       SOURCES test_decimal_rounding.cc)
fx_add_test(test_decimal_sat            SOURCES test_decimal_sat.cc)
fx_add_test(test_decimal_string         SOURCES test_decimal_string.cc)
fx_add_test(test_decimal_numeric_limits SOURCES test_decimal_numeric_limits.cc)
fx_add_test(test_decimal_c_api          SOURCES test_decimal_c_api.c)
fx_add_test(test_decimal_n9_2_c_api     SOURCES test_decimal_n9_2_c_api.c)
fx_add_test(test_decimal_n18_2_c_api    SOURCES test_decimal_n18_2_c_api.c)
fx_add_test(test_decimal_n18_4_c_api    SOURCES test_decimal_n18_4_c_api.c)
fx_add_test(test_decimal_string_c       SOURCES test_decimal_string_c.c)
fx_add_test(test_decimal_rescale        SOURCES test_decimal_rescale.cc)
fx_add_test(test_decimal_n19_2_c_api    SOURCES test_decimal_n19_2_c_api.c)
fx_add_test(test_decimal_n19_4_c_api    SOURCES test_decimal_n19_4_c_api.c)
fx_add_test(test_decimal_math           SOURCES test_decimal_math.cc)
fx_add_test(test_decimal_math2          SOURCES test_decimal_math2.cc)
fx_add_test(test_decimal_simd           SOURCES test_decimal_simd.cc)
fx_add_test(test_decimal_n18_6_c_api    SOURCES test_decimal_n18_6_c_api.c)
fx_add_test(test_decimal_n18_8_c_api    SOURCES test_decimal_n18_8_c_api.c)
fx_add_test(test_decimal_n19_6_c_api    SOURCES test_decimal_n19_6_c_api.c)

# ---------------------------------------------------------------------------
#  Hash / Stream / Stress / Debug tests
# ---------------------------------------------------------------------------
fx_add_test(test_hash                   SOURCES test_hash.cpp)
fx_add_test(test_decimal_hash           SOURCES test_decimal_hash.cc)
fx_add_test(test_stream                 SOURCES test_stream.cpp)
fx_add_test(test_decimal_stream         SOURCES test_decimal_stream.cc)
fx_add_test(test_int128_stress          SOURCES test_int128_stress.cpp)
fx_add_test(test_debug_assert           SOURCES test_debug_assert.cpp)
