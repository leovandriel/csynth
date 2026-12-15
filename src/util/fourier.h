#ifndef CSYNTH_FOURIER_H
#define CSYNTH_FOURIER_H

#include <complex.h>
#include <float.h>
#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "./math.h"

#define DB_RANGE 80.0

bool fourier_is_power_of_two(size_t value)
{
    return value != 0 && (value & (value - 1)) == 0;
}

// Smallest power of two at least as large as value, or zero on overflow.
size_t fourier_next_power_of_two(size_t value)
{
    size_t power = 1;
    while (power < value)
    {
        if (power > SIZE_MAX / 2)
        {
            return 0;
        }
        power *= 2;
    }
    return power;
}

double fourier_value_to_db(double value)
{
    return 20.0 * log10(value > DBL_MIN ? value : DBL_MIN);
}

double fourier_db_to_value(double value)
{
    return pow(10.0, value / 20.0);
}

// In-place radix-2 FFT. Even large offline renders need no scratch arrays.
void fourier_fft(complex double *samples, size_t count, bool inverse)
{
    if (!fourier_is_power_of_two(count))
    {
        return;
    }

    // Reverse the index bits to put the smallest even/odd pairs together.
    for (size_t i = 1, j = 0; i < count; i++)
    {
        size_t bit = count / 2;
        while (j & bit)
        {
            j ^= bit;
            bit >>= 1;
        }
        j ^= bit;
        if (i < j)
        {
            complex double tmp = samples[i];
            samples[i] = samples[j];
            samples[j] = tmp;
        }
    }

    // Combine pairs of transforms, doubling their size at each stage.
    for (size_t half = 1; half < count; half *= 2)
    {
        double angle = (inverse ? M_PI : -M_PI) / (double)half;
        for (size_t k = 0; k < half; k++)
        {
            complex double twiddle = cexp(I * angle * (double)k);
            for (size_t i = k; i < count; i += 2 * half)
            {
                complex double even = samples[i];
                complex double odd = twiddle * samples[i + half];
                samples[i] = even + odd;
                samples[i + half] = even - odd;
            }
        }
    }
    if (inverse)
    {
        for (size_t i = 0; i < count; i++)
        {
            samples[i] /= (double)count;
        }
    }
}

void fourier_transform(double *in_buffer, size_t in_size, size_t in_offset, double *out_buffer)
{
    complex double fft_buffer[in_size];
    for (size_t i = 0; i < in_size; i++)
    {
        double hanning = (0.5 - 0.5 * cos(2.0 * M_PI * (double)i / (double)in_size));
        fft_buffer[i] = in_buffer[(in_offset + i) % in_size] * hanning;
    }
    fourier_fft(fft_buffer, in_size, false);
    for (size_t j = 0; j < in_size / 2; j++)
    {
        out_buffer[j] = cabs(fft_buffer[j]) / (double)in_size;
    }
}

uint32_t fourier_value_to_color(double value)
{
    double scaled = (double)0x100 * (fourier_value_to_db(value) + DB_RANGE) / DB_RANGE;
    uint32_t clamped = (uint32_t)math_clamp(scaled, 0.0, (double)0xFF);
    return 0xFF000000 | (clamped << 16) | (clamped << 8) | clamped;
}

double fourier_color_to_value(uint32_t color)
{
    return fourier_db_to_value((double)(color & 0xFF) / (double)0x100 * DB_RANGE - DB_RANGE);
}

void fourier_to_rgb(double *in_buffer, size_t in_offset, uint32_t *out_buffer, size_t out_pitch, size_t width, size_t height)
{
    for (size_t j = 0; j < height; j++)
    {
        for (size_t i = 0; i < width; i++)
        {
            out_buffer[j * out_pitch + i] = fourier_value_to_color(in_buffer[((i + in_offset) % width + 1) * height - j - 1]);
        }
    }
}

bool fourier_interpolate_max(double *array, size_t index, double bin_size, double *frequency_out, double *db_out)
{
    double frequency = (double)index * bin_size;
    double db = fourier_value_to_db(array[index]);
    if (index == 0)
    {
        *frequency_out = 0.0;
        *db_out = db;
        return false;
    }
    double a = fourier_value_to_db(array[index - 1]);
    double b = fourier_value_to_db(array[index + 1]);
    if (db < a || db < b)
    {
        *frequency_out = frequency;
        *db_out = db;
        return false;
    }
    double denom = a + b - 2.0 * db;
    if (denom != 0.0)
    {
        double delta = 0.5 * (a - b) / denom;
        frequency += delta * bin_size;
        db -= 0.25 * (a - b) * delta;
    }
    *frequency_out = frequency;
    *db_out = db;
    return true;
}

void fourier_find_dominant(double *array, size_t window_size, size_t sample_rate, double *frequency_out, double *db_out)
{
    if (window_size < 2)
    {
        *frequency_out = 0.0;
        *db_out = fourier_value_to_db(0.0);
        return;
    }
    fourier_transform(array, window_size, 0, array);
    size_t index = 0;
    for (size_t j = 1; j + 1 < window_size / 2; j++)
    {
        if (array[index] < array[j])
        {
            index = j;
        }
    }
    double bin_size = (double)sample_rate / (double)window_size;
    fourier_interpolate_max(array, index, bin_size, frequency_out, db_out);
}

#endif // CSYNTH_FOURIER_H
