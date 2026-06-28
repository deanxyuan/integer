#pragma once

#include <cstdint>
#include <limits>
#include <cassert>
#include <string>
#if !defined(FX_HAS_INT128)
#include <cmath>  // modf() for fx_int128 from_double path
#endif

#include "fx/detail/platform.h"
#include "fx/detail/type_traits.h"
#include "fx/detail/pow10.h"
#include "fx/detail/decimal_traits.h"
#include "fx/detail/decimal_rounding.h"

#if FX_DEBUG
#  include <cassert>
#endif

#if __cplusplus >= 201402L || (defined(_MSVC_LANG) && _MSVC_LANG >= 201402L)
#define FX_DEC_CONSTEXPR constexpr
#else
#define FX_DEC_CONSTEXPR inline
#endif

namespace fx {

// ============================================================================
//  Parse result for from_string / try_from_string
// ============================================================================

/** Result of parsing a decimal from a string. */
enum class ParseResult {
    OK = 0,        /**< Parsed exactly, no saturation. */
    SATURATED = 1, /**< Parsed successfully but value was clamped to MAX/MIN. */
    INVALID = -1   /**< Invalid format: NULL, empty, non-numeric, etc. */
};

template <int Precision, int Scale, rounding_mode Round = rounding_mode::HALF_UP>
class decimal {
    using Storage = typename decimal_storage<Precision>::type;
    using WiderType = typename decimal_wider<Storage>::type;

    Storage raw_;

    // Compile-time constraints
    static_assert(Precision >= 1 && Precision <= 19,
        "Precision must be in [1, 19]");
    static_assert(Scale >= 0 && Scale <= Precision,
        "Scale must be in [0, Precision]");

    // Scale factor = 10^Scale
    static constexpr Storage scale_factor = static_cast<Storage>(
        detail::pow10<Scale>::value);

    // Max/min raw values: ±(10^Precision - 1)
    static constexpr Storage max_raw() {
        return static_cast<Storage>(detail::pow10<Precision>::value - 1);
    }
    static constexpr Storage min_raw() {
        return static_cast<Storage>(-(detail::pow10<Precision>::value - 1));
    }

    // Runtime pow10 (constexpr): 10^n for n in [0, Scale].
    // Used by rescale() to avoid instantiating detail::pow10 with negative
    // template argument when both branches of if/else are compiled.
    // Returns Storage type so that P=19 (int128) can hold values > INT64_MAX.
    // Both Scale and NewScale are template parameters, so the argument is a
    // compile-time constant and this function is evaluated at compile time.
    static constexpr Storage runtime_pow10(int n) {
        return (n <= 0) ? Storage(1) : Storage(10) * runtime_pow10(n - 1);
    }

    // Private constructor from raw
    FX_DEC_CONSTEXPR explicit decimal(Storage raw, int) : raw_(raw) {}

    // Wide division with rounding: (num / den) with rounding mode applied.
    // Works on the wider intermediate type so that P<=18 (int64_t storage,
    // int128 wider) does not need to truncate the intermediate before dividing.
    // Returns the rounded quotient as WiderType; callers handle Storage clamping.
    // `den` must be positive (it is always scale_factor = 10^Scale).
    static FX_DEC_CONSTEXPR WiderType round_wide(WiderType num, Storage den) {
        WiderType wden(den);
        WiderType q = num / wden;   // truncates toward zero
        WiderType r = num % wden;   // same sign as num

        if (Round == rounding_mode::TRUNCATE) {
            return q;
        }

        if (Round == rounding_mode::CEILING) {
            if (r > WiderType(0))
                q = q + WiderType(1);
            return q;
        }

        if (Round == rounding_mode::FLOOR) {
            if (r < WiderType(0))
                q = q - WiderType(1);
            return q;
        }

        // HALF_UP, HALF_DOWN, HALF_EVEN: compare |r| with half of denominator
        WiderType abs_r = (r < WiderType(0)) ? WiderType(0) - r : r;
        WiderType half = wden / WiderType(2);

        if (Round == rounding_mode::HALF_UP) {
            if (abs_r >= half) {
                // Round away from zero
                q = (r >= WiderType(0)) ? q + WiderType(1) : q - WiderType(1);
            }
            return q;
        }

        if (Round == rounding_mode::HALF_DOWN) {
            if (abs_r > half) {
                q = (r >= WiderType(0)) ? q + WiderType(1) : q - WiderType(1);
            }
            return q;
        }

        // HALF_EVEN (banker's rounding)
        if (abs_r > half) {
            q = (r >= WiderType(0)) ? q + WiderType(1) : q - WiderType(1);
        } else if (abs_r == half) {
            // Exactly half: round to even quotient
            bool q_is_odd = (q % WiderType(2)) != WiderType(0);
            if (q_is_odd) {
                q = (r >= WiderType(0)) ? q + WiderType(1) : q - WiderType(1);
            }
        }
        return q;
    }

    // round_wide_signed: handles division where denominator can be negative.
    // abs_num, abs_den are the absolute values (positive).
    // orig_num, orig_den are the original signed values.
    // Returns the correctly rounded quotient with proper sign.
    static FX_DEC_CONSTEXPR WiderType round_wide_signed(
            WiderType abs_num, WiderType abs_den,
            WiderType orig_num, WiderType orig_den) {
        WiderType q = abs_num / abs_den;  // positive quotient
        WiderType r = abs_num % abs_den;  // positive remainder

        bool result_negative = ((orig_num < WiderType(0)) != (orig_den < WiderType(0)));

        if (Round == rounding_mode::TRUNCATE) {
            return result_negative ? (WiderType(0) - q) : q;
        }

        // For CEILING and FLOOR, we need the signed quotient and remainder
        // to determine direction. Use the result sign.
        if (Round == rounding_mode::CEILING) {
            if (r > WiderType(0)) {
                if (!result_negative) q = q + WiderType(1); // positive: round up
                // negative: already truncated toward zero (ceiling direction)
            }
            return result_negative ? (WiderType(0) - q) : q;
        }

        if (Round == rounding_mode::FLOOR) {
            if (r > WiderType(0)) {
                if (result_negative) q = q + WiderType(1); // negative: round down (more negative)
                // positive: already truncated toward zero (floor direction)
            }
            return result_negative ? (WiderType(0) - q) : q;
        }

        // HALF_UP, HALF_DOWN, HALF_EVEN: symmetric rounding
        WiderType half = abs_den / WiderType(2);

        if (Round == rounding_mode::HALF_UP) {
            if (r >= half) q = q + WiderType(1);
            return result_negative ? (WiderType(0) - q) : q;
        }

        if (Round == rounding_mode::HALF_DOWN) {
            if (r > half) q = q + WiderType(1);
            return result_negative ? (WiderType(0) - q) : q;
        }

        // HALF_EVEN
        if (r > half) {
            q = q + WiderType(1);
        } else if (r == half) {
            bool q_is_odd = (q % WiderType(2)) != WiderType(0);
            if (q_is_odd) q = q + WiderType(1);
        }
        return result_negative ? (WiderType(0) - q) : q;
    }

public:
    using storage_type = Storage;

    // Constants
    static constexpr int precision = Precision;
    static constexpr int scale = Scale;

    // Default construction (zero)
    FX_DEC_CONSTEXPR decimal() : raw_(0) {}

    // Explicit integer construction — SFINAE to exclude:
    //   - decimal types (handled by copy/move constructors)
    //   - floating-point types (handled by template constructor below)
    // This ensures the integer constructor is the most specialized for integer types.
    template <typename T,
              typename std::enable_if<
                  std::is_integral<T>::value &&
                  !is_decimal<typename std::decay<T>::type>::value,
                  int>::type = 0>
    FX_DEC_CONSTEXPR explicit decimal(T n) {
        // n * 10^Scale, with overflow check
        WiderType scaled = (WiderType)(int64_t)n * scale_factor;
        if (scaled > max_raw()) raw_ = max_raw();
        else if (scaled < min_raw()) raw_ = min_raw();
        else raw_ = (Storage)scaled;
    }

    // Explicit floating-point construction — SFINAE to exclude:
    //   - integer types (handled by integer constructor above)
    //   - decimal types (handled by copy/move constructors)
    template <typename T,
              typename std::enable_if<
                  std::is_floating_point<T>::value &&
                  !is_decimal<typename std::decay<T>::type>::value,
                  int>::type = 0>
    FX_DEC_CONSTEXPR explicit decimal(T val) {
        // Delegate to from_double for proper saturation handling
        *this = from_double((double)val);
    }

    // Static factories
    FX_DEC_CONSTEXPR static decimal from_raw(Storage raw) {
        return decimal(raw, 0);
    }

    FX_DEC_CONSTEXPR static decimal from_int(int64_t n) {
        return decimal(n);
    }

    FX_DEC_CONSTEXPR static decimal from_float(float f) {
        if (f != f) return from_raw(0); // NaN check (NaN != NaN)
        float scaled = f * (float)scale_factor;
        if (scaled >= (float)max_raw()) return from_raw(max_raw());
        if (scaled <= (float)min_raw()) return from_raw(min_raw());
        return from_raw((Storage)scaled);
    }

    FX_DEC_CONSTEXPR static decimal from_double(double d) {
        if (d != d) return from_raw(0); // NaN check (NaN != NaN)
        double scaled = d * (double)scale_factor;
        if (scaled >= (double)max_raw()) return from_raw(max_raw());
        if (scaled <= (double)min_raw()) return from_raw(min_raw());
#if defined(FX_HAS_INT128)
        return from_raw((__int128)scaled);
#else
        // fx_int128 has no double constructor; for P≤18 (int64_t storage),
        // the direct cast works. For P=19 (fx_int128 storage), we need
        // a different approach — but P=19 with fx_int128 (MSVC) is not
        // supported for constexpr operations anyway.
        return from_raw((Storage)scaled);
#endif
    }

    // from_string: parses "123456.78" format
    // Returns zero on failure.
    static decimal from_string(const char* str) {
        ParseResult r;
        return from_string(str, r);
    }

    // from_string with full parse result indication.
    // result is set to OK (exact), SATURATED (clamped), or INVALID (bad format).
    static decimal from_string(const char* str, ParseResult& result) {
        result = ParseResult::INVALID;
        if (!str || !*str) return from_raw(0);

        bool negative = false;
        const char* p = str;
        if (*p == '-') { negative = true; p++; }
        else if (*p == '+') { p++; }

        if (*p == '\0') return from_raw(0); // just a sign

        // Parse integer part digits — use WiderType (guaranteed no overflow:
        // max integer part ≤ 10^P-S < WiderType max for all defined P≤19/S≥0)
        WiderType int_part = 0;
        int frac_digits = 0;
        WiderType frac_part = 0;

        while (*p && *p != '.') {
            if (*p < '0' || *p > '9') return from_raw(0);
            int_part = int_part * 10 + (*p - '0');
            p++;
        }

        if (*p == '.') {
            p++;
            while (*p) {
                if (*p < '0' || *p > '9') return from_raw(0);
                if (frac_digits < Scale) {
                    frac_part = frac_part * 10 + (*p - '0');
                    frac_digits++;
                }
                // Extra digits beyond Scale are ignored (could round)
                p++;
            }
        }

        // Pad fractional part to Scale digits
        while (frac_digits < Scale) {
            frac_part *= 10;
            frac_digits++;
        }

        // Combine: int_part * 10^Scale + frac_part
        WiderType combined = int_part * scale_factor + frac_part;
        if (negative) combined = WiderType(0) - combined;

        // Clamp and determine result
        WiderType hi = (WiderType)max_raw();
        WiderType lo = (WiderType)min_raw();

        if (combined > hi) {
            result = ParseResult::SATURATED;
            return from_raw(max_raw());
        }
        if (combined < lo) {
            result = ParseResult::SATURATED;
            return from_raw(min_raw());
        }
        result = ParseResult::OK;
        return from_raw((Storage)combined);
    }

    // Conversions
    FX_DEC_CONSTEXPR float to_float() const {
        return (float)((double)raw_ / (double)scale_factor);
    }
    FX_DEC_CONSTEXPR double to_double() const {
        return (double)raw_ / (double)scale_factor;
    }
    FX_DEC_CONSTEXPR int64_t to_int() const {
        return (int64_t)(raw_ / scale_factor);
    }
    FX_DEC_CONSTEXPR Storage raw() const { return raw_; }
    FX_DEC_CONSTEXPR int64_t integer_part() const {
        return (int64_t)(raw_ / scale_factor); // truncates toward zero
    }
    FX_DEC_CONSTEXPR int64_t fractional_part() const {
        return (int64_t)(raw_ % scale_factor); // keeps sign
    }

    std::string to_string() const {
        if (raw_ == 0) {
            if (Scale == 0) return std::string("0");
            std::string result = "0.";
            result.append(Scale, '0');
            return result;
        }

        bool neg = raw_ < 0;
        // Use WiderType to handle abs(MIN) overflow
        WiderType abs_raw = neg ? (WiderType(0) - (WiderType)raw_) : (WiderType)raw_;

        int64_t int_part = (int64_t)(abs_raw / scale_factor);
        int64_t frac_part = (int64_t)(abs_raw % scale_factor);

        std::string result;
        if (neg) result += '-';

        // Integer part
        if (int_part == 0) {
            result += '0';
        } else {
            std::string int_str;
            while (int_part > 0) {
                int_str += (char)('0' + int_part % 10);
                int_part /= 10;
            }
            for (int i = (int)int_str.size() - 1; i >= 0; i--)
                result += int_str[i];
        }

        // Fractional part
        if (Scale > 0) {
            result += '.';
            std::string frac_str;
            for (int i = 0; i < Scale; i++) {
                frac_str += (char)('0' + frac_part % 10);
                frac_part /= 10;
            }
            for (int i = Scale - 1; i >= 0; i--)
                result += frac_str[i];
        }

        return result;
    }

    // Arithmetic operators
    FX_DEC_CONSTEXPR decimal operator+(decimal rhs) const {
        WiderType result = (WiderType)raw_ + (WiderType)rhs.raw_;
#if FX_DEBUG
        assert(result >= (WiderType)min_raw() && result <= (WiderType)max_raw()
               && "decimal::operator+ overflow");
#endif
        return from_raw((Storage)result);
    }

    FX_DEC_CONSTEXPR decimal operator-(decimal rhs) const {
        WiderType result = (WiderType)raw_ - (WiderType)rhs.raw_;
#if FX_DEBUG
        assert(result >= (WiderType)min_raw() && result <= (WiderType)max_raw()
               && "decimal::operator- overflow");
#endif
        return from_raw((Storage)result);
    }

    FX_DEC_CONSTEXPR decimal operator*(decimal rhs) const {
        WiderType tmp = (WiderType)raw_ * (WiderType)rhs.raw_;
        // Divide by 10^Scale with rounding, using wider-type arithmetic
        WiderType rounded = round_wide(tmp, scale_factor);
#if FX_DEBUG
        assert(rounded >= (WiderType)min_raw() && rounded <= (WiderType)max_raw()
               && "decimal::operator* overflow");
#endif
        return from_raw((Storage)rounded);
    }

    FX_DEC_CONSTEXPR decimal operator/(decimal rhs) const {
#if FX_DEBUG
        assert(rhs.raw_ != 0 && "decimal::operator/ division by zero");
#endif
        if (FX_UNLIKELY(rhs.raw_ == 0)) {
            if (raw_ == 0) return from_raw(0);
            return (raw_ > 0) ? from_raw(max_raw()) : from_raw(min_raw());
        }
        WiderType num = (WiderType)raw_ * scale_factor;
        WiderType den = (WiderType)rhs.raw_;
        // round_wide works on signed values; sign of den matters for FLOOR/CEILING
        WiderType abs_num = (num < WiderType(0)) ? (WiderType(0) - num) : num;
        WiderType abs_den = (den < WiderType(0)) ? (WiderType(0) - den) : den;
        WiderType rounded = round_wide_signed(abs_num, abs_den, num, den);
#if FX_DEBUG
        assert(rounded >= (WiderType)min_raw() && rounded <= (WiderType)max_raw()
               && "decimal::operator/ overflow");
#endif
        return from_raw((Storage)rounded);
    }

    FX_DEC_CONSTEXPR decimal operator-() const {
#if FX_DEBUG
        assert(raw_ != min_raw() && "decimal::operator- overflow on negation");
#endif
        if (raw_ == min_raw()) return from_raw(max_raw()); // saturation
        return from_raw(-raw_);
    }

    // Compound assignment
    FX_DEC_CONSTEXPR decimal& operator+=(decimal rhs) { *this = *this + rhs; return *this; }
    FX_DEC_CONSTEXPR decimal& operator-=(decimal rhs) { *this = *this - rhs; return *this; }
    FX_DEC_CONSTEXPR decimal& operator*=(decimal rhs) { *this = *this * rhs; return *this; }
    FX_DEC_CONSTEXPR decimal& operator/=(decimal rhs) { *this = *this / rhs; return *this; }

    // Saturating arithmetic
    FX_DEC_CONSTEXPR decimal add_sat(decimal rhs) const {
        WiderType result = (WiderType)raw_ + (WiderType)rhs.raw_;
        if (result > max_raw()) return from_raw(max_raw());
        if (result < min_raw()) return from_raw(min_raw());
        return from_raw((Storage)result);
    }

    FX_DEC_CONSTEXPR decimal sub_sat(decimal rhs) const {
        WiderType result = (WiderType)raw_ - (WiderType)rhs.raw_;
        if (result > max_raw()) return from_raw(max_raw());
        if (result < min_raw()) return from_raw(min_raw());
        return from_raw((Storage)result);
    }

    FX_DEC_CONSTEXPR decimal mul_sat(decimal rhs) const {
        WiderType tmp = (WiderType)raw_ * (WiderType)rhs.raw_;
        WiderType rounded = round_wide(tmp, scale_factor);
        if (rounded > max_raw()) return from_raw(max_raw());
        if (rounded < min_raw()) return from_raw(min_raw());
        return from_raw((Storage)rounded);
    }

    FX_DEC_CONSTEXPR decimal div_sat(decimal rhs) const {
#if FX_DEBUG
        assert(rhs.raw_ != 0 && "decimal::div_sat division by zero");
#endif
        if (FX_UNLIKELY(rhs.raw_ == 0)) {
            if (raw_ == 0) return from_raw(0);
            return (raw_ > 0) ? from_raw(max_raw()) : from_raw(min_raw());
        }
        WiderType num = (WiderType)raw_ * scale_factor;
        WiderType den = (WiderType)rhs.raw_;
        WiderType abs_num = (num < WiderType(0)) ? (WiderType(0) - num) : num;
        WiderType abs_den = (den < WiderType(0)) ? (WiderType(0) - den) : den;
        WiderType rounded = round_wide_signed(abs_num, abs_den, num, den);
        if (rounded > max_raw()) return from_raw(max_raw());
        if (rounded < min_raw()) return from_raw(min_raw());
        return from_raw((Storage)rounded);
    }

    // Negation with saturation
    FX_DEC_CONSTEXPR decimal neg_sat() const {
        if (raw_ == min_raw()) return from_raw(max_raw());
        return from_raw(-raw_);
    }

    // Rescale to a different scale (same precision)
    // Returns decimal<Precision, NewScale, Round>
    // Example: decimal<18,2>(1.23).rescale<4>() -> decimal<18,4>(1.2300)
    // raw changes: 123 -> 12300 (multiply by 10^(NewScale - Scale))
    template <int NewScale>
    FX_DEC_CONSTEXPR decimal<Precision, NewScale, Round> rescale() const {
        static_assert(NewScale >= 0 && NewScale <= Precision,
            "NewScale must be in [0, Precision]");
        using Target = decimal<Precision, NewScale, Round>;

        if (NewScale == Scale) {
            return Target::from_raw(raw_);
        }

        if (NewScale > Scale) {
            // Multiply raw by 10^(NewScale - Scale) — no rounding needed
            // Use runtime_pow10 to avoid instantiating pow10 with negative argument
            // when both branches are compiled. NewScale - Scale is a compile-time
            // constant, so the constexpr function is evaluated at compile time.
            WiderType factor = (WiderType)runtime_pow10(NewScale - Scale);
            WiderType result = (WiderType)raw_ * factor;
            if (result > (WiderType)max_raw())
                return Target::from_raw(max_raw());
            if (result < (WiderType)min_raw())
                return Target::from_raw(min_raw());
            return Target::from_raw((Storage)result);
        } else {
            // Divide raw by 10^(Scale - NewScale), with rounding
            Storage divisor = (Storage)runtime_pow10(Scale - NewScale);
            WiderType rounded = round_wide((WiderType)raw_, divisor);
            if (rounded > (WiderType)max_raw())
                return Target::from_raw(max_raw());
            if (rounded < (WiderType)min_raw())
                return Target::from_raw(min_raw());
            return Target::from_raw((Storage)rounded);
        }
    }

    // Comparison
    FX_DEC_CONSTEXPR bool operator==(decimal rhs) const { return raw_ == rhs.raw_; }
    FX_DEC_CONSTEXPR bool operator!=(decimal rhs) const { return raw_ != rhs.raw_; }
    FX_DEC_CONSTEXPR bool operator<(decimal rhs) const { return raw_ < rhs.raw_; }
    FX_DEC_CONSTEXPR bool operator<=(decimal rhs) const { return raw_ <= rhs.raw_; }
    FX_DEC_CONSTEXPR bool operator>(decimal rhs) const { return raw_ > rhs.raw_; }
    FX_DEC_CONSTEXPR bool operator>=(decimal rhs) const { return raw_ >= rhs.raw_; }

    // Query
    FX_DEC_CONSTEXPR bool is_zero() const { return raw_ == 0; }
    FX_DEC_CONSTEXPR bool is_negative() const { return raw_ < 0; }
    FX_DEC_CONSTEXPR bool is_positive() const { return raw_ > 0; }

    // Value operations
    FX_DEC_CONSTEXPR decimal abs() const {
        if (raw_ == min_raw()) return from_raw(max_raw());
        return (raw_ < 0) ? from_raw(-raw_) : *this;
    }

    FX_DEC_CONSTEXPR static decimal min(decimal a, decimal b) {
        return (a.raw_ <= b.raw_) ? a : b;
    }

    FX_DEC_CONSTEXPR static decimal max(decimal a, decimal b) {
        return (a.raw_ >= b.raw_) ? a : b;
    }

    FX_DEC_CONSTEXPR static decimal clamp(decimal v, decimal lo, decimal hi) {
        if (v.raw_ < lo.raw_) return lo;
        if (v.raw_ > hi.raw_) return hi;
        return v;
    }

    // Rounding to integer — returns same type with fractional part removed.
    // All methods are no-ops when Scale == 0.
    // Results that exceed the representable range are saturated to max/min.

    /** Truncate toward zero: 3.7 -> 3, -3.7 -> -3 */
    FX_DEC_CONSTEXPR decimal trunc() const {
        if (Scale == 0) return *this;
        Storage int_raw = (Storage)((WiderType)raw_ / scale_factor * scale_factor);
        return from_raw(int_raw);
    }

    /** Round half away from zero: 3.5 -> 4, -3.5 -> -4, 3.4 -> 3 */
    FX_DEC_CONSTEXPR decimal round() const {
        if (Scale == 0) return *this;
        WiderType q = (WiderType)raw_ / scale_factor;
        WiderType r = (WiderType)raw_ % scale_factor;
        WiderType abs_r = (r < WiderType(0)) ? -r : r;
        WiderType half = WiderType(scale_factor / 2);
        if (abs_r >= half) {
            q = (raw_ >= Storage(0)) ? q + WiderType(1) : q - WiderType(1);
        }
        WiderType result = q * WiderType(scale_factor);
        if (result > WiderType(max_raw())) return from_raw(max_raw());
        if (result < WiderType(min_raw())) return from_raw(min_raw());
        return from_raw((Storage)result);
    }

    /** Floor (toward negative infinity): 3.7 -> 3, -3.7 -> -4 */
    FX_DEC_CONSTEXPR decimal floor() const {
        if (Scale == 0) return *this;
        WiderType q = (WiderType)raw_ / scale_factor;
        WiderType r = (WiderType)raw_ % scale_factor;
        if (r < WiderType(0)) q -= WiderType(1);
        WiderType result = q * WiderType(scale_factor);
        if (result > WiderType(max_raw())) return from_raw(max_raw());
        if (result < WiderType(min_raw())) return from_raw(min_raw());
        return from_raw((Storage)result);
    }

    /** Ceil (toward positive infinity): 3.2 -> 4, -3.2 -> -3 */
    FX_DEC_CONSTEXPR decimal ceil() const {
        if (Scale == 0) return *this;
        WiderType q = (WiderType)raw_ / scale_factor;
        WiderType r = (WiderType)raw_ % scale_factor;
        if (r > WiderType(0)) q += WiderType(1);
        WiderType result = q * WiderType(scale_factor);
        if (result > WiderType(max_raw())) return from_raw(max_raw());
        if (result < WiderType(min_raw())) return from_raw(min_raw());
        return from_raw((Storage)result);
    }

    /** Square root. Negative input returns zero. */
    FX_DEC_CONSTEXPR decimal sqrt() const {
        if (raw_ <= Storage(0)) return from_raw(Storage(0));

        WiderType n = (WiderType)raw_ * (WiderType)scale_factor;
        if (n <= WiderType(0)) return from_raw(Storage(0));

        /* Newton-Raphson integer sqrt */
        WiderType s = WiderType(1);
        {
            WiderType tmp = n;
            int bits = 0;
            while (tmp > WiderType(0)) { bits++; tmp = tmp >> 1; }
            s = WiderType(1) << ((bits + 1) / 2);
        }
        {
            int i;
            for (i = 0; i < 8; i++) {
                if (s <= WiderType(0)) break;
                s = (s + n / s) / WiderType(2);
            }
        }
        if (s * s > n) s = s - WiderType(1);
        if ((s + WiderType(1)) * (s + WiderType(1)) <= n) s = s + WiderType(1);

        return from_raw(static_cast<Storage>(s));
    }

    /** Linear interpolation: *this + (b - *this) * t */
    FX_DEC_CONSTEXPR decimal lerp(decimal b, decimal t) const {
        decimal diff = b - *this;
        decimal prod = diff * t;
        return *this + prod;
    }
};

} // namespace fx

namespace std {

template <int P, int S, fx::rounding_mode R>
class numeric_limits<fx::decimal<P, S, R>> {
public:
    static constexpr bool is_specialized = true;
    static constexpr bool is_signed = true;
    static constexpr bool is_integer = false;
    static constexpr bool is_exact = true;
    static constexpr bool has_infinity = false;
    static constexpr bool has_quiet_NaN = false;
    static constexpr bool has_signaling_NaN = false;
    static constexpr bool has_denorm_loss = false;
    static constexpr std::float_round_style round_style = std::round_indeterminate;
    static constexpr bool is_iec559 = false;
    static constexpr bool is_bounded = true;
    static constexpr bool is_modulo = false;
    static constexpr int digits = P;
    static constexpr int digits10 = P;
    static constexpr int max_digits10 = P + 1;
    static constexpr int radix = 10;
    static constexpr int min_exponent = 0;
    static constexpr int min_exponent10 = 0;
    static constexpr int max_exponent = 0;
    static constexpr int max_exponent10 = 0;
    static constexpr bool traps = false;
    static constexpr bool tinyness_before = false;

    static FX_DEC_CONSTEXPR fx::decimal<P, S, R> min() noexcept {
        return fx::decimal<P, S, R>::from_raw(1);
    }
    static FX_DEC_CONSTEXPR fx::decimal<P, S, R> max() noexcept {
        return fx::decimal<P, S, R>::from_raw(
            static_cast<typename fx::decimal<P, S, R>::storage_type>(
                detail::pow10<P>::value - 1));
    }
    static FX_DEC_CONSTEXPR fx::decimal<P, S, R> lowest() noexcept {
        return fx::decimal<P, S, R>::from_raw(
            static_cast<typename fx::decimal<P, S, R>::storage_type>(
                -(detail::pow10<P>::value - 1)));
    }
    static FX_DEC_CONSTEXPR fx::decimal<P, S, R> epsilon() noexcept {
        return fx::decimal<P, S, R>::from_raw(1);
    }
    static FX_DEC_CONSTEXPR fx::decimal<P, S, R> round_error() noexcept {
        return fx::decimal<P, S, R>::from_raw(1); // HALF_UP: 0.5 * scale -> at most 1 unit
    }
};

template <int P, int S, fx::rounding_mode R>
struct hash<fx::decimal<P, S, R>> {
    size_t operator()(const fx::decimal<P, S, R>& v) const noexcept {
        const auto& raw = v.raw();
        if (sizeof(raw) <= 8) {
            /* P ≤ 18: storage ≤ int64_t, hash losslessly */
            return std::hash<int64_t>()(static_cast<int64_t>(raw));
        }
        /* P = 19: storage is 128-bit. 提取两个 64 位半部组合哈希。 */
        uint64_t lo, hi;
#if defined(FX_HAS_INT128)
        lo = static_cast<uint64_t>(raw);
        hi = static_cast<uint64_t>(raw >> 64);
#else
        /* MSVC + fx_int128: 通过 operator int64_t() 取 lo，hi 为结构体成员 */
        lo = static_cast<uint64_t>(static_cast<int64_t>(raw));
        hi = static_cast<uint64_t>(
            static_cast<const fx::fx_int128&>(raw).hi);
#endif
        return std::hash<uint64_t>()(lo)
             ^ (std::hash<uint64_t>()(hi) + 0x9e3779b97f4a7c15ULL
                + (lo << 6) + (lo >> 2));
    }
};

} // namespace std

#include <ostream>

template <int P, int S, fx::rounding_mode R>
std::ostream& operator<<(std::ostream& os, const fx::decimal<P, S, R>& v) {
    os << v.to_string();
    return os;
}

namespace fx {

// Predefined aliases — P≤9 (int32_t storage)
using dec9_2 = decimal<9, 2>;
using dec9_4 = decimal<9, 4>;
using dec9_6 = decimal<9, 6>;

// Predefined aliases — P≤18 (int64_t storage)
using dec18_2 = decimal<18, 2>;
using dec18_4 = decimal<18, 4>;
using dec18_6 = decimal<18, 6>;
using dec18_8 = decimal<18, 8>;

// Predefined aliases — P=19 (int128 storage)
using dec19_2 = decimal<19, 2>;
using dec19_4 = decimal<19, 4>;
using dec19_6 = decimal<19, 6>;

} // namespace fx
