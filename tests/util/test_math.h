#include "../../src/util/math.h"
#include "./test.h"

void test_math_pow_int(void)
{
    assert_double_equal(math_pow_int(0.0, 0), 0.0);
    assert_double_equal(math_pow_int(1.0, 0), 1.0);
    assert_double_equal(math_pow_int(0.0, 1), 0.0);
    assert_double_equal(math_pow_int(1.0, 1), 1.0);
    assert_double_equal(math_pow_int(0.0, 2), 0.0);
    assert_double_equal(math_pow_int(1.0, 2), 1.0);
    assert_double_equal(math_pow_int(0.5, 0), 1.0);
    assert_double_equal(math_pow_int(0.5, 1), 0.5);
    assert_double_equal(math_pow_int(0.5, 2), 0.25);
    assert_double_equal(math_pow_int(0.5, 3), 0.125);
    assert_double_equal(math_pow_int(0.5, 4), 0.0625);
    assert_double_equal(math_pow_int(0.5, 6), 0.015625);
}

void test_math_sqrt_0to1(void)
{
    assert_double_equal(math_sqrt_0to1(0.0) - sqrt(0.0), 0.0);
    assert_double_equal(math_sqrt_0to1(1.0) - sqrt(1.0), 0.0);
    assert_double_equal(math_sqrt_0to1(0.25) - sqrt(0.25), 0.0);
    assert_double_equal(math_sqrt_0to1(0.5) - sqrt(0.5), -0.0147990888788553);
    assert_double_equal(math_sqrt_0to1(0.75) - sqrt(0.75), -0.0121792499382847);
}

void test_math_gamma(void)
{
    assert_double_equal(math_gamma(0.0, 0), 0.0);
    assert_double_equal(math_gamma(0.5, 0), 0.0);
    assert_double_equal(math_gamma(1.0, 0), 1.0);
    assert_double_equal(math_gamma(0.5, 0), 0.0);
    assert_double_equal(math_gamma(0.0, 1), 0.0);
    assert_double_equal(math_gamma(0.5, 1), 0.5);
    assert_double_equal(math_gamma(1.0, 1), 1.0);
    assert_double_equal(math_gamma(0.0, 2), 0.0);
    assert_double_equal(math_gamma(0.5, 2), 0.75);
    assert_double_equal(math_gamma(1.0, 2), 1.0);
}

static void test_math_audio(void)
{
    // Include negative phase, many complete turns and fractional harmonics.
    for (int i = -8192; i <= 8192; i++)
    {
        double turns = i / 71.3;
        assert(fabs(math_cos_turns(turns) - cos(2 * PI * turns)) < 1e-12);
        assert(fabs(math_sin_turns(turns) - sin(2 * PI * turns)) < 1e-12);
        double x = i / 256.;
        assert(fabs(math_exp(x) / exp(x) - 1) < 2e-7);
    }
    assert_double_equal(math_exp(0), 1);
    assert_double_equal(math_exp(-1e6), 0);
    assert_double_equal(math_cos_turns(.25), 0);
    assert_double_equal(math_cos_turns(-.5), -1);
}

void test_math(void)
{
    test_math_audio();
    assert_long_equal(math_period_samples(1.0 / 48000), 48000);
    assert_long_equal(math_period_samples(1.0 / 4.6), 5);
    assert_long_equal(math_period_samples(0), 0);
    assert_long_equal(math_period_samples(-1), 0);
    assert_long_equal(math_period_samples(NAN), 0);
    assert_long_equal(math_period_samples(DBL_MIN), 0);
    assert_double_equal(math_lerp(4, 2, .25), 3.5);
    assert_double_equal(math_smoothstep(-1), 0);
    assert_double_equal(math_smoothstep(.25), .15625);
    assert_double_equal(math_smoothstep(2), 1);
    test_math_pow_int();
    test_math_sqrt_0to1();
    test_math_gamma();
}