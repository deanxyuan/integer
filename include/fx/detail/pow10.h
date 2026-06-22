#pragma once

#include "fx/detail/platform.h"
#include "fx/detail/int128.h"

#include <cstdint>

namespace fx {
namespace detail {

// ============================================================================
//  pow10_64 — compile-time 10^N for int64_t (N = 0..18)
// ============================================================================

template <int N>
struct pow10_64;

template <>
struct pow10_64<0> {
    static constexpr int64_t value = 1;
};

template <int N>
struct pow10_64 {
    static constexpr int64_t value = pow10_64<N - 1>::value * 10;
};

// ============================================================================
//  pow10_128 — compile-time 10^N for int128 (N = 0..38)
// ============================================================================

#if defined(FX_HAS_INT128)

template <int N>
struct pow10_128;

template <>
struct pow10_128<0> {
    static constexpr __int128 value = 1;
};

template <int N>
struct pow10_128 {
    static constexpr __int128 value = pow10_128<N - 1>::value * 10;
};

#else

// fx_int128 fallback: constexpr multiplication may not work on all compilers,
// so we provide explicit constants for the critical range 0..38.

template <int N>
struct pow10_128;

template <>
struct pow10_128<0> {
    static constexpr fx_int128 value = fx_int128(1);
};
template <>
struct pow10_128<19> {
    static constexpr fx_int128 value = fx_int128(0, INT64_C(1000000000000000000));
};
template <>
struct pow10_128<20> {
    static constexpr fx_int128 value = fx_int128(5, INT64_C(7766279631452241920));
};
template <>
struct pow10_128<21> {
    static constexpr fx_int128 value = fx_int128(54, INT64_C(3875820019684212736));
};
template <>
struct pow10_128<22> {
    static constexpr fx_int128 value = fx_int128(542, INT64_C(1864712049423024128));
};
template <>
struct pow10_128<23> {
    static constexpr fx_int128 value = fx_int128(5421, INT64_C(200376420520689664));
};
template <>
struct pow10_128<24> {
    static constexpr fx_int128 value = fx_int128(54210, INT64_C(2003764205206896640));
};
template <>
struct pow10_128<25> {
    static constexpr fx_int128 value = fx_int128(542101, INT64_C(1590897978359414784));
};
template <>
struct pow10_128<26> {
    static constexpr fx_int128 value = fx_int128(5421010, INT64_C(15908979783594147840));
};
template <>
struct pow10_128<27> {
    static constexpr fx_int128 value = fx_int128(INT64_C(54210108), INT64_C(11515845246265065472));
};
template <>
struct pow10_128<28> {
    static constexpr fx_int128 value = fx_int128(INT64_C(542101086), INT64_C(4477988020393345024));
};
template <>
struct pow10_128<29> {
    static constexpr fx_int128 value = fx_int128(INT64_C(5421010862), INT64_C(7886392056514347008));
};
template <>
struct pow10_128<30> {
    static constexpr fx_int128 value = fx_int128(INT64_C(54210108624), INT64_C(5076944270305263616));
};
template <>
struct pow10_128<31> {
    static constexpr fx_int128 value = fx_int128(INT64_C(542101086242), INT64_C(-4570789151462018688));
};
template <>
struct pow10_128<32> {
    static constexpr fx_int128 value = fx_int128(INT64_C(5421010862427), INT64_C(-8814370667025083648));
};
template <>
struct pow10_128<33> {
    static constexpr fx_int128 value = fx_int128(INT64_C(54210108624275), INT64_C(4089650035136921600));
};
template <>
struct pow10_128<34> {
    static constexpr fx_int128 value = fx_int128(INT64_C(542101086242752), INT64_C(4003012203950112768));
};
template <>
struct pow10_128<35> {
    static constexpr fx_int128 value = fx_int128(INT64_C(5421010862427522), INT64_C(3136633892082024448));
};
template <>
struct pow10_128<36> {
    static constexpr fx_int128 value = fx_int128(INT64_C(54210108624275221), INT64_C(-5527148859988858752));
};
template <>
struct pow10_128<37> {
    static constexpr fx_int128 value = fx_int128(INT64_C(542101086242752217), INT64_C(68739955140067328));
};
template <>
struct pow10_128<38> {
    static constexpr fx_int128 value = fx_int128(INT64_C(5421010862427522170), INT64_C(687399551400673280));
};

#endif // FX_HAS_INT128

// ============================================================================
//  pow10<N> — unified accessor, selects narrowest type for 10^N
// ============================================================================

template <int N>
struct pow10;

// N = 0..18 : int64_t
template <> struct pow10<0>  { using type = int64_t; static constexpr type value = 1; };
template <> struct pow10<1>  { using type = int64_t; static constexpr type value = 10; };
template <> struct pow10<2>  { using type = int64_t; static constexpr type value = 100; };
template <> struct pow10<3>  { using type = int64_t; static constexpr type value = 1000; };
template <> struct pow10<4>  { using type = int64_t; static constexpr type value = 10000; };
template <> struct pow10<5>  { using type = int64_t; static constexpr type value = 100000; };
template <> struct pow10<6>  { using type = int64_t; static constexpr type value = 1000000; };
template <> struct pow10<7>  { using type = int64_t; static constexpr type value = 10000000; };
template <> struct pow10<8>  { using type = int64_t; static constexpr type value = 100000000; };
template <> struct pow10<9>  { using type = int64_t; static constexpr type value = 1000000000; };
template <> struct pow10<10> { using type = int64_t; static constexpr type value = 10000000000LL; };
template <> struct pow10<11> { using type = int64_t; static constexpr type value = 100000000000LL; };
template <> struct pow10<12> { using type = int64_t; static constexpr type value = 1000000000000LL; };
template <> struct pow10<13> { using type = int64_t; static constexpr type value = 10000000000000LL; };
template <> struct pow10<14> { using type = int64_t; static constexpr type value = 100000000000000LL; };
template <> struct pow10<15> { using type = int64_t; static constexpr type value = 1000000000000000LL; };
template <> struct pow10<16> { using type = int64_t; static constexpr type value = 10000000000000000LL; };
template <> struct pow10<17> { using type = int64_t; static constexpr type value = 100000000000000000LL; };
template <> struct pow10<18> { using type = int64_t; static constexpr type value = 1000000000000000000LL; };

// N = 19 : int128 (10^19 exceeds int64_t max)
#if defined(FX_HAS_INT128)
template <> struct pow10<19> { using type = __int128; static constexpr type value = static_cast<__int128>(1000000000000000000LL) * 10; };
#else
template <> struct pow10<19> { using type = fx_int128; static constexpr type value = pow10_128<19>::value; };
#endif

} // namespace detail
} // namespace fx
