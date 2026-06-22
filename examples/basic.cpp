/**
 * @file basic.cpp
 * @brief Basic C++ example for the integer fixed-point library
 *
 * Demonstrates template class usage, constexpr, and ADL math functions.
 */

#include <iostream>
#include <iomanip>

#include "fx/fx.hpp"

int main()
{
    std::cout << "=== integer fixed-point library: C++ example ===" << std::endl;
    std::cout << std::setprecision(6) << std::fixed;

    /* --- Basic arithmetic with operator overloading --- */
    fx::q16 a = fx::q16::from_float(3.14f);
    fx::q16 b = fx::q16::from_float(2.0f);

    std::cout << "\na = " << a.to_float()
              << ", b = " << b.to_float() << std::endl;
    std::cout << "  a + b = " << (a + b).to_float() << std::endl;
    std::cout << "  a - b = " << (a - b).to_float() << std::endl;
    std::cout << "  a * b = " << (a * b).to_float() << std::endl;
    std::cout << "  a / b = " << (a / b).to_float() << std::endl;

    /* --- ADL math functions (unqualified calls in namespace fx) --- */
    {
        using namespace fx;
        fx::q16 x = fx::q16::from_float(0.5f);
        std::cout << "\nx = " << x.to_float() << std::endl;
        std::cout << "  sqrt(x)  = " << sqrt(x).to_float() << std::endl;
        std::cout << "  sin(x)   = " << sin(x).to_float() << std::endl;
        std::cout << "  cos(x)   = " << cos(x).to_float() << std::endl;
        std::cout << "  exp(x)   = " << exp(x).to_float() << std::endl;
        std::cout << "  log(x)   = " << log(x).to_float() << std::endl;
    }

    /* --- Compile-time arithmetic (works in constexpr contexts with C++14+) --- */
    fx::q16 c1 = fx::q16::from_float(1.5f);
    fx::q16 c2 = fx::q16::from_float(2.5f);
    fx::q16 c3 = c1 + c2;
    fx::q16 c4 = c1 * c2;
    std::cout << "\narithmetic: " << c1.to_float() << " + " << c2.to_float()
              << " = " << c3.to_float() << std::endl;
    std::cout << "arithmetic: " << c1.to_float() << " * " << c2.to_float()
              << " = " << c4.to_float() << std::endl;

    /* --- Saturating arithmetic --- */
    fx::q16 big = fx::q16::from_raw(INT32_MAX - 1000);
    fx::q16 addend = fx::q16::from_float(100.0f);
    std::cout << "\nSaturating arithmetic:" << std::endl;
    std::cout << "  big + 100 (normal):  " << (big + addend).to_float() << std::endl;
    std::cout << "  big + 100 (saturate): " << big.add_sat(addend).to_float() << std::endl;

    /* --- Multiple Q formats --- */
    fx::q1_15  v1 = fx::q1_15::from_float(0.75f);
    fx::q8_24  v2 = fx::q8_24::from_float(42.5f);
    fx::q32_32 v3 = fx::q32_32::from_double(123456.789);
    std::cout << "\nQ1.15  0.75       = " << v1.to_float() << std::endl;
    std::cout << "Q8.24  42.5       = " << v2.to_float() << std::endl;
    std::cout << "Q32.32 123456.789 = " << v3.to_double() << std::endl;

    /* --- SIMD batch operations --- */
    {
        const size_t N = 8;
        fx::q16 va[N], vb[N], vc[N];
        for (size_t i = 0; i < N; i++) {
            va[i] = fx::q16::from_float((float)i);
            vb[i] = fx::q16::from_float((float)(i + 1));
        }
        fx::add_array(va, vb, vc, N);
        std::cout << "\nSIMD batch add (8 elements):" << std::endl;
        for (size_t i = 0; i < N; i++) {
            std::cout << "  " << va[i].to_float() << " + " << vb[i].to_float()
                      << " = " << vc[i].to_float() << std::endl;
        }
    }

    std::cout << "\nDone." << std::endl;
    return 0;
}
