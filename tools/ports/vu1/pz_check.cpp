// Checks PZ in ps2x_vu1_gen.h (product-sum results at the edges of the float range) against the
// interpreter's rules (VU1Interpreter::normalizeFmacExactResult). Standalone, no runtime needed:
//   cl /nologo /O2 /EHsc /std:c++17 pz_check.cpp && pz_check.exe      (from a VS x64 prompt)
// Exit code = number of failures. The inputs are volatile so the compiler can't fold the float
// operations under its own rounding mode.
#include "ps2x_vu1_gen.h"

#include <cstdio>

using namespace ps2x::vu1gen;

namespace
{
    uint32_t bitsOf(float f)
    {
        uint32_t b;
        std::memcpy(&b, &f, 4);
        return b;
    }

    float fromBits(uint32_t b)
    {
        float f;
        std::memcpy(&f, &b, 4);
        return f;
    }

    int failures = 0;

    void check(const char *name, float accIn, float aIn, float bIn, bool subtract, uint32_t want)
    {
        volatile float accV = accIn, aV = aIn, bV = bIn;
        const unsigned csr = _mm_getcsr();
        _mm_setcsr((csr & ~0x6000u) | 0x6000u | 0x8000u | 0x0040u); // as run(): round to zero, FTZ, DAZ
        const __m128 acc = _mm_set1_ps(accV), a = _mm_set1_ps(aV), b = _mm_set1_ps(bV);
        const __m128 raw = subtract ? _mm_sub_ps(acc, _mm_mul_ps(a, b)) : _mm_add_ps(acc, _mm_mul_ps(a, b));
        const __m128 r = subtract ? PZ<true>(raw, acc, a, b) : PZ<false>(raw, acc, a, b);
        _mm_setcsr(csr);
        const bool ok = laneBits(r, 0) == want;
        failures += ok ? 0 : 1;
        std::printf("%-34s float %08X PZ %08X want %08X %s\n", name, laneBits(raw, 0), laneBits(r, 0), want,
                    ok ? "ok" : "FAIL");
    }
}

int main()
{
    const float fltMax = fromBits(0x7F7FFFFFu), nearMax = fromBits(0x7F7FFFFEu);
    // Zero and below FLT_MIN: a zero with the exact value's sign.
    check("tiny negative product + 0", 0.0f, -1e-20f, 1e-20f, false, 0x80000000u);
    check("sum below FLT_MIN keeps its sign", 1.2e-38f, -1.0e-19f, 1.3e-19f, false, 0x80000000u);
    check("x - x is +0", 6.0f, 2.0f, 3.0f, true, 0x00000000u);
    check("-0 + -0 is -0", -0.0f, -0.0f, 5.0f, false, 0x80000000u);
    // Above FLT_MAX: +-FLT_MAX.
    check("saturated product - 1", -1.0f, 3.0e38f, 2.0f, false, 0x7F7FFFFFu);
    check("msub overflow", 1.0f, 3.0e38f, -2.0f, true, 0x7F7FFFFFu);
    check("saturated product cancels acc", nearMax, fltMax, -47.0f, false, 0xFF7FFFFFu); // TIF's skinning case
    // Unchanged: ordinary values, and a flushed product next to a normal acc (FTZ, as the game thread).
    check("ordinary madd", 1.0f, 2.0f, 3.0f, false, bitsOf(7.0f));
    check("flushed product leaves 1.0", 1.0f, -1e-20f, 1e-20f, false, 0x3F800000u);
    std::printf("%d failure(s)\n", failures);
    return failures;
}
