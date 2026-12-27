//usr/bin/gcc "$0" -o bin/inspect_alias -Wall -Wextra -O3 -lm && ./bin/inspect_alias "$@"; exit $?
#include <stdlib.h>

#include "../../src/func/gen/gens.h"
#include "../../src/io/sampler.h"
#include "../../src/util/fourier.h"

// Use an odd number of complete cycles. Every harmonic lands in one FFT
// bin, and folding does not put the first aliases back on those harmonics.
#define WINDOW 65536
static double complex samples[WINDOW];

static void measure(const char *name, Func *tone, size_t cycles, size_t stride)
{
    Sampler *sampler = sampler_create(SAMPLE_RATE, ARGS_FUNC(tone));
    if (!sampler)
    {
        exit(EXIT_FAILURE);
    }
    // Measure the oscillator before PCM quantization or clipping.
    for (size_t i = 0; i < WINDOW; i++)
    {
        sampler_eval_next(&sampler->eval);
        samples[i] = gen_eval(sampler->channels[0], &sampler->eval);
    }
    sampler_free(sampler);
    fourier_fft(samples, WINDOW, false);

    double fundamental = cabs(samples[cycles]);
    double residual = 0;
    double peak = 0;
    size_t strongest = 0;
    for (size_t i = 0; i <= WINDOW / 2; i++)
    {
        // Valid bins are cycles, cycles + stride * cycles, ...
        if (i >= cycles && i < WINDOW / 2 && (i - cycles) % (stride * cycles) == 0)
        {
            continue;
        }
        double magnitude = cabs(samples[i]);
        // DC and Nyquist have no negative-frequency partner.
        residual += magnitude * magnitude * (i == 0 || i == WINDOW / 2 ? .5 : 1);
        if (magnitude > peak)
        {
            strongest = i;
            peak = magnitude;
        }
    }
    double bin_hz = (double)SAMPLE_RATE / WINDOW;
    printf("%8.2f  %-20s %8.2f  %9.1f  %9.2f\n", (double)cycles * bin_hz, name, 2 * fundamental / WINDOW,
           fourier_value_to_db(sqrt(residual) / fundamental), (double)strongest * bin_hz);
}

int main(void)
{
    // Other dB compares energy outside the expected harmonics to the fundamental.
    // Peak Hz locates the strongest such bin, even when only roundoff remains.
    puts("Pitch Hz  Oscillator           1st amp   Other dB    Peak Hz");
    double pitches[] = {110, 440, 1760, 3520};
    for (size_t i = 0; i < ARRAY_SIZE(pitches); i++)
    {
        size_t cycles = (size_t)(pitches[i] * WINDOW / SAMPLE_RATE) | 1;
        double hz = (double)cycles * SAMPLE_RATE / WINDOW;
        measure("square", square_(hz), cycles, 2);
        measure("bandlimited_square", bandlimited_square_(hz), cycles, 2);
        measure("saw", saw_(hz), cycles, 1);
        measure("bandlimited_saw", bandlimited_saw_(hz), cycles, 1);
    }
    func_free();
    return 0;
}
