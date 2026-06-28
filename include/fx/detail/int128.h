#pragma once

#include <cstdint>

#include "fx/detail/platform.h"
#include "fx/common/bit_ops.h"

#if defined(FX_HAS_MSVC_MUL128)
#include <intrin.h>
#endif

namespace fx {

// ============================================================================
//  fx_int128 — minimal software int128 for platforms without __int128
// ============================================================================

#if !defined(FX_HAS_INT128)

// Helper: unsigned 64x64 -> 128 multiply
static inline void fx__mul64u(uint64_t a, uint64_t b,
                               uint64_t* hi, uint64_t* lo)
{
#if defined(FX_HAS_MSVC_MUL128)
    *lo = _umul128(a, b, hi);
#else
    // 32-bit decomposition fallback
    uint64_t a_lo = (uint32_t)a;
    uint64_t a_hi = a >> 32;
    uint64_t b_lo = (uint32_t)b;
    uint64_t b_hi = b >> 32;

    uint64_t m0 = a_lo * b_lo;
    uint64_t m1 = a_lo * b_hi;
    uint64_t m2 = a_hi * b_lo;
    uint64_t m3 = a_hi * b_hi;

    uint64_t middle = (m0 >> 32) + (uint32_t)m1 + (uint32_t)m2;
    *lo = (m0 & 0xFFFFFFFF) | (middle << 32);
    *hi = m3 + (m1 >> 32) + (m2 >> 32) + (middle >> 32);
#endif
}

struct fx_int128 {
    int64_t lo;
    int64_t hi;

    constexpr fx_int128() : lo(0), hi(0) {}
    constexpr fx_int128(int64_t v) : lo(v), hi(v < 0 ? -1 : 0) {}
    constexpr fx_int128(int64_t h, int64_t l) : lo(l), hi(h) {}

    // ---- Arithmetic operators (constexpr on C++14+; inline-only for C++11 compat) ----

    inline fx_int128 operator+(const fx_int128& rhs) const {
        uint64_t rlo = (uint64_t)lo + (uint64_t)rhs.lo;
        uint64_t rhi = (uint64_t)hi + (uint64_t)rhs.hi + (rlo < (uint64_t)lo ? 1 : 0);
        return fx_int128((int64_t)rhi, (int64_t)rlo);
    }

    inline fx_int128 operator-(const fx_int128& rhs) const {
        uint64_t rlo = (uint64_t)lo - (uint64_t)rhs.lo;
        uint64_t rhi = (uint64_t)hi - (uint64_t)rhs.hi - ((uint64_t)lo < (uint64_t)rhs.lo ? 1 : 0);
        return fx_int128((int64_t)rhi, (int64_t)rlo);
    }

    inline fx_int128 operator*(const fx_int128& rhs) const {
        bool neg = (hi < 0) != (rhs.hi < 0);

        /* 取绝对值。注：-2^127（hi=INT64_MIN, lo=0）取反后为自身
         * （补码没有 +2^127），但第二段取反会抵消此误差，乘法结果正确。
         * 中间结果若被 operator double() 等方法消费则可能产生错误值。 */
        uint64_t lo_a = (uint64_t)lo;
        uint64_t hi_a = (uint64_t)hi;
        if (hi < 0) {
            lo_a = ~lo_a + 1;
            hi_a = ~hi_a + (lo_a == 0 ? 1 : 0);
        }
        uint64_t lo_b = (uint64_t)rhs.lo;
        uint64_t hi_b = (uint64_t)rhs.hi;
        if (rhs.hi < 0) {
            lo_b = ~lo_b + 1;
            hi_b = ~hi_b + (lo_b == 0 ? 1 : 0);
        }

        // lo_a * lo_b -> t1_hi:t1_lo (full 128-bit result)
        uint64_t t1_hi, t1_lo;
        fx__mul64u(lo_a, lo_b, &t1_hi, &t1_lo);

        // hi_a * lo_b -> t2_lo (only low 64 bits needed for 128-bit result)
        uint64_t t2_lo;
        { uint64_t unused; fx__mul64u(hi_a, lo_b, &unused, &t2_lo); }

        // lo_a * hi_b -> t3_lo (only low 64 bits needed)
        uint64_t t3_lo;
        { uint64_t unused; fx__mul64u(lo_a, hi_b, &unused, &t3_lo); }

        // result_lo = t1_lo
        // result_hi = t1_hi + t2_lo + t3_lo
        uint64_t rlo = t1_lo;
        uint64_t rhi = t1_hi + t2_lo;
        rhi += t3_lo;
        // Note: any carry beyond 128 bits is truncated

        if (neg) {
            rlo = ~rlo + 1;
            rhi = ~rhi + (rlo == 0 ? 1 : 0);
        }

        return fx_int128((int64_t)rhi, (int64_t)rlo);
    }

    inline fx_int128 operator/(const fx_int128& rhs) const {
        // Determine result sign
        bool neg = (hi < 0) != (rhs.hi < 0);

        // Get absolute values
        fx_int128 dvd = *this;
        fx_int128 dvs = rhs;
        if (dvd.hi < 0) dvd = -dvd;
        if (dvs.hi < 0) dvs = -dvs;

        // Check for division by zero or divisor > dividend
        if (dvs.hi == 0 && dvs.lo == 0)
            return fx_int128(0);  // undefined, return 0
        if (dvd < dvs)
            return fx_int128(0);

        // Find highest set bit in dividend — O(1) via CLZ
        int shift = 0;
        {
            fx_int128 tmp = dvd;
            if (tmp.hi != 0) {
                shift = 127 - clz64((uint64_t)tmp.hi);
            } else {
                shift = 63 - clz64((uint64_t)tmp.lo);
            }
        }

        // Long division: shift-and-subtract
        fx_int128 quotient(0);
        fx_int128 remainder(0);
        for (int i = shift; i >= 0; i--) {
            remainder = remainder << 1;
            // Set bit i of dividend into remainder's bit 0
            if (i >= 64) {
                if ((uint64_t)dvd.hi & ((uint64_t)1 << (i - 64)))
                    remainder.lo |= 1;
            } else {
                if ((uint64_t)dvd.lo & ((uint64_t)1 << i))
                    remainder.lo |= 1;
            }
            if (remainder >= dvs) {
                remainder = remainder - dvs;
                if (i >= 64)
                    quotient.hi |= ((int64_t)1 << (i - 64));
                else
                    quotient.lo |= ((int64_t)1 << i);
            }
        }

        if (neg) quotient = -quotient;
        return quotient;
    }

    inline fx_int128 operator%(const fx_int128& rhs) const {
        return *this - (*this / rhs) * rhs;
    }

    inline fx_int128& operator+=(const fx_int128& rhs) { *this = *this + rhs; return *this; }
    inline fx_int128& operator-=(const fx_int128& rhs) { *this = *this - rhs; return *this; }
    inline fx_int128& operator*=(const fx_int128& rhs) { *this = *this * rhs; return *this; }
    inline fx_int128& operator/=(const fx_int128& rhs) { *this = *this / rhs; return *this; }
    inline fx_int128& operator%=(const fx_int128& rhs) { *this = *this % rhs; return *this; }

    inline fx_int128& operator++()    { *this += fx_int128(1); return *this; }       // prefix ++x
    inline fx_int128  operator++(int) { fx_int128 tmp = *this; ++(*this); return tmp; } // postfix x++
    inline fx_int128& operator--()    { *this -= fx_int128(1); return *this; }       // prefix --x
    inline fx_int128  operator--(int) { fx_int128 tmp = *this; --(*this); return tmp; } // postfix x--

    inline fx_int128 operator-() const {
        // Handle -(-2^127): two's complement negation is self-inverse for min value
        if (hi == INT64_MIN && lo == 0) {
            // -2^127 cannot be negated; saturate to max value
            return fx_int128(INT64_MAX, INT64_MAX);
        }
        uint64_t rlo = ~(uint64_t)lo + 1;
        int64_t rhi = ~hi + (rlo == 0 ? 1 : 0);
        return fx_int128(rhi, (int64_t)rlo);
    }

    inline fx_int128 operator~() const {
        return fx_int128(~hi, ~lo);
    }

    // ---- Bitwise operators ----

    inline fx_int128 operator&(const fx_int128& rhs) const {
        return fx_int128(hi & rhs.hi, lo & rhs.lo);
    }

    inline fx_int128 operator|(const fx_int128& rhs) const {
        return fx_int128(hi | rhs.hi, lo | rhs.lo);
    }

    inline fx_int128 operator^(const fx_int128& rhs) const {
        return fx_int128(hi ^ rhs.hi, lo ^ rhs.lo);
    }

    inline fx_int128 operator<<(int shift) const {
        if (shift <= 0) return *this;
        if (shift >= 128) return fx_int128(0);
        if (shift >= 64) return fx_int128((int64_t)((uint64_t)lo << (shift - 64)), 0);
        /* All shifts via unsigned intermediateto avoid signed left-shift UB */
        int64_t rlo = (int64_t)((uint64_t)lo << shift);
        int64_t rhi = (int64_t)(((uint64_t)hi << shift) | ((uint64_t)lo >> (64 - shift)));
        return fx_int128(rhi, rlo);
    }

    inline fx_int128 operator>>(int shift) const {
        if (shift <= 0) return *this;
        if (shift >= 128) return fx_int128(hi < 0 ? -1 : 0);
        if (shift >= 64) return fx_int128(hi < 0 ? -1 : 0, hi >> (shift - 64));
        int64_t rhi = hi >> shift;
        int64_t rlo = ((uint64_t)lo >> shift) | ((uint64_t)hi << (64 - shift));
        return fx_int128(rhi, rlo);
    }

    // ---- Comparison operators ----

    inline bool operator==(const fx_int128& rhs) const { return lo == rhs.lo && hi == rhs.hi; }
    inline bool operator!=(const fx_int128& rhs) const { return lo != rhs.lo || hi != rhs.hi; }

    inline bool operator<(const fx_int128& rhs) const {
        if (hi != rhs.hi) return hi < rhs.hi;
        return (uint64_t)lo < (uint64_t)rhs.lo;
    }

    inline bool operator>(const fx_int128& rhs) const {
        if (hi != rhs.hi) return hi > rhs.hi;
        return (uint64_t)lo > (uint64_t)rhs.lo;
    }

    inline bool operator<=(const fx_int128& rhs) const { return !(*this > rhs); }
    inline bool operator>=(const fx_int128& rhs) const { return !(*this < rhs); }

    // ---- Conversions ----

    explicit operator int64_t() const { return lo; }
    explicit operator bool() const { return lo != 0 || hi != 0; }

    // Convert to double (may lose precision for large values).
    // Explicit so that implicit fx_int128 → double doesn't happen accidentally,
    // but C-style casts and static_cast work.
    explicit operator double() const {
        bool neg = (hi < 0);
        uint64_t abs_lo = (uint64_t)lo;
        uint64_t abs_hi = (uint64_t)hi;
        if (neg) {
            abs_lo = ~abs_lo + 1;
            abs_hi = ~abs_hi + (abs_lo == 0 ? 1 : 0);
        }
        double val;
        if (abs_hi == 0) {
            val = (double)(int64_t)abs_lo;
        } else {
            val = (double)(int64_t)abs_hi * 18446744073709551616.0
                + (double)(uint64_t)abs_lo;
        }
        return neg ? -val : val;
    }
};

#endif // !FX_HAS_INT128

} // namespace fx
