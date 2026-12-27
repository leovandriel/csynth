#include "../../../src/func/gen/gens.h"
#include "../../util/test.h"

// Check the recurrence against a direct sum at two sample rates, including
// signed pitch changes between compute ticks and partials exactly at Nyquist.
static void test_bandlimited_series(void)
{
    double pitches[] = {440, -7350, 2756.25, 8000, 12000, 22050, 0, 24000, 27000, 110};
    size_t rates[] = {44100, 48000};
    for (size_t r = 0; r < ARRAY_SIZE(rates); r++)
    {
        Func *hz = param(EvalParamVelocity);
        Gen *square_wave = gen_create(bandlimited_square(hz));
        Gen *saw_wave = gen_create(bandlimited_saw(hz));
        double phase = 0;
        Eval eval = {0};
        eval.params[EvalParamPitchTick] = 1.0 / (double)rates[r];
        for (size_t i = 0; i < 200; i++)
        {
            double pitch = pitches[i % ARRAY_SIZE(pitches)];
            eval.params[EvalParamVelocity] = pitch;
            double odd = 0, all = 0;
            for (int n = 1; pitch && 2 * n * fabs(pitch) < (double)rates[r]; n++)
            {
                double term = sin(2 * M_PI * n * phase) / n;
                all += n % 2 ? term : -term;
                if (n % 2)
                {
                    odd += term;
                }
            }
            assert(fabs(gen_eval(square_wave, &eval) - 4 * odd / M_PI) < 1e-10);
            assert(fabs(gen_eval(saw_wave, &eval) - 2 * all / M_PI) < 1e-10);
            phase += pitch * eval.params[EvalParamPitchTick];
            phase -= floor(phase);
        }
        gen_free(square_wave);
        gen_free(saw_wave);
    }
}

// At 44.1 kHz, 2205 samples cover 22 cycles of A4. Each 20 Hz bin is
// orthogonal to the others, so a 15.4 kHz partial cannot leak into 15.5 kHz.
static double test_bandlimited_amplitude(Func *tone, double hz)
{
    Gen *gen = gen_create(tone);
    Eval eval = {0};
    eval.params[EvalParamPitchTick] = 1.0 / 44100;
    double x = 0, y = 0;
    for (int i = 0; i < 2205; i++)
    {
        double value = gen_eval(gen, &eval);
        double angle = 2 * M_PI * hz * i / 44100;
        x += value * cos(angle);
        y += value * sin(angle);
    }
    gen_free(gen);
    return 2 * hypot(x, y) / 2205;
}

void test_bandlimited(void)
{
    test_bandlimited_series();
    Func *sq = bandlimited_square_(440);
    Func *ramp = bandlimited_saw_(440);
    assert(fabs(test_bandlimited_amplitude(sq, 15400) - 4 / (35 * M_PI)) < 1e-10);
    assert(fabs(test_bandlimited_amplitude(ramp, 880) - 1 / M_PI) < 1e-10);
    assert(test_bandlimited_amplitude(square_(440), 540) > .01);
    assert(test_bandlimited_amplitude(saw_(440), 15500) > .005);
    assert(test_bandlimited_amplitude(sq, 540) < 1e-10);
    assert(test_bandlimited_amplitude(sq, 15500) < 1e-10);
    assert(test_bandlimited_amplitude(ramp, 15500) < 1e-10);

    // The limit is the highest harmonic number, including for odd-only waves.
    Gen *gen = gen_create(harmonics_create(_(.0625), 2, bandlimited_square_weight));
    for (int pass = 0; pass < 2; pass++)
    {
        for (int i = 0; i < 11; i++)
        {
            assert(fabs(gen_eval(gen, NULL) - 4 * sin(2 * M_PI * i / 16) / M_PI) < 1e-12);
        }
        gen_reset(gen);
    }
    gen_free(gen);
    func_free();
}
