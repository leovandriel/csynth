#include "../../src/util/fourier.h"
#include "./test.h"

void test_fourier_fft(void)
{
    complex double samples[4] = {1.0, 2.0, 3.0, 4.0};
    fourier_fft(samples, 4, false);
    assert_complex_equal(samples[0], 10.0);
    assert_complex_equal(samples[1], -2.0 + 2.0i);
    assert_complex_equal(samples[2], -2.0);
    assert_complex_equal(samples[3], -2.0 - 2.0i);
}

void test_fourier_fft_inverse(void)
{
    complex double samples[4] = {10.0, -2.0 + 2.0i, -2.0, -2.0 - 2.0i};
    fourier_fft(samples, 4, true);
    assert_complex_equal(samples[0], 1.0);
    assert_complex_equal(samples[1], 2.0);
    assert_complex_equal(samples[2], 3.0);
    assert_complex_equal(samples[3], 4.0);
}

void test_fourier_fft_both(void)
{
    complex double samples[8] = {1.0, -2.0, 3.0, -4.0, 1.0, 2.0, 3.0, 4.0};
    fourier_fft(samples, 8, false);
    fourier_fft(samples, 8, true);
    assert_complex_equal(samples[0], 1.0);
    assert_complex_equal(samples[1], -2.0);
    assert_complex_equal(samples[2], 3.0);
    assert_complex_equal(samples[3], -4.0);
    assert_complex_equal(samples[4], 1.0);
    assert_complex_equal(samples[5], 2.0);
    assert_complex_equal(samples[6], 3.0);
    assert_complex_equal(samples[7], 4.0);
}

void test_fourier(void)
{
    assert_long_equal(fourier_next_power_of_two(1), 1);
    assert_long_equal(fourier_next_power_of_two(8), 8);
    assert_long_equal(fourier_next_power_of_two(9), 16);
    assert_long_equal(fourier_next_power_of_two(SIZE_MAX), 0);

    test_fourier_fft();
    test_fourier_fft_inverse();
    test_fourier_fft_both();

    // A shifted impulse has unit magnitude and a known phase in every bin.
    complex double impulse[32] = {0};
    impulse[3] = 1;
    fourier_fft(impulse, 32, false);
    for (size_t k = 0; k < 32; k++)
    {
        complex double expected = cexp(-2 * M_PI * I * 3 * (double)k / 32);
        assert_double_range(cabs(impulse[k] - expected), 0, 1e-12);
    }

    double samples[64] = {0};
    double frequency, db;
    fourier_find_dominant(samples, 64, 6400, &frequency, &db);
    assert_double_equal(frequency, 0.0);
    assert_double_equal(db, fourier_value_to_db(0.0));
    for (size_t i = 0; i < 64; i++)
    {
        samples[i] = sin(2.0 * M_PI * (double)i / 8.0);
    }
    fourier_find_dominant(samples, 64, 6400, &frequency, &db);
    assert_double_range(frequency, 799.99, 800.01);
}
