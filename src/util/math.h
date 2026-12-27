#ifndef CSYNTH_MATH_H
#define CSYNTH_MATH_H

#include <complex.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>

#define PI 3.14159265358979323846264338327950288

/** Nearest whole number of samples in one period, or zero for an unusable tick. */
size_t math_period_samples(double tick)
{
    if (!(tick > 0))
    {
        return 0;
    }
    double samples = round(1.0 / tick);
    return samples < (double)SIZE_MAX ? (size_t)samples : 0;
}

double math_sqrt_0to1(double base)
{
    union
    {
        double d;
        uint64_t u;
    } cast;
    cast.d = base;
    cast.u = (cast.u >> 1) + (1ULL << 61);
    double result = cast.d;
    return (6.0 / 13.0) * (result + base / result);
}

double math_pow_int(double base, int exp)
{
    if (base == 0.0)
    {
        return 0.0;
    }
    if (exp < 0)
    {
        base = 1.0 / base;
        exp = -exp;
    }
    double result = 1.0;
    while (exp > 0)
    {
        if (exp & 1)
        {
            result *= base;
        }
        base *= base;
        exp >>= 1;
    }
    return result;
}

double math_gamma(double value, int gamma)
{
    return 1 - math_pow_int(1 - value, gamma);
}

double math_clamp(double value, double min, double max)
{
    return value <= max ? (value >= min ? value : min) : max;
}

/** Audio-rate cosine. Fold a full turn onto a quarter sine, x in [-1, 1].
 * Interpolate (sin(pi*x/2) / x - 1) / (1 - x*x) at Chebyshev nodes in x*x.
 * The factored form hits peaks and zero crossings exactly. */
static inline double math_cos_turns(double turns)
{
    double x = 1 - 4 * fabs(turns - nearbyint(turns));
    double z = x * x;
    double p = -5.430422025722214e-8;
    p = 3.540397442847132e-6 + z * p;
    p = -.00015689746956614473 + z * p;
    p = .004524855270126449 + z * p;
    p = -.07516777068867896 + z * p;
    p = .5707963267945819 + z * p;
    return x + x * (1 - z) * p;
}

static inline double math_sin_turns(double turns) { return math_cos_turns(.25 - turns); }

/** Audio-rate approximation of exp(x). Factor out the nearest power of two
 * so the Taylor series only has to cover [-ln(2)/2, ln(2)/2]. */
static inline double math_exp(double x)
{
    // Beyond these limits even a double rounds to zero or infinity.
    x = math_clamp(x, -746, 710);
    int n = (int)nearbyint(x * M_LOG2E);
    double t = x - n * M_LN2;
    double p = 1. / 120 + t / 720;
    p = 1. / 24 + t * p;
    p = 1. / 6 + t * p;
    p = .5 + t * p;
    return ldexp(1 + t * (1 + t * p), n);
}

/** Interpolate from left to right. Allow extrapolation outside [0, 1]. */
double math_lerp(double left, double right, double amount)
{
    return left + (right - left) * amount;
}

/** Ease from zero to one with a flat slope at both ends. */
double math_smoothstep(double x)
{
    x = math_clamp(x, 0, 1);
    return x * x * (3 - 2 * x);
}

#endif // CSYNTH_MATH_H
