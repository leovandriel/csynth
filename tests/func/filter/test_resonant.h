#include "../../../src/func/filter/filters.h"
#include "../../../src/func/gen/impulse.h"
#include "../../../src/util/fourier.h"
#include "../../util/test.h"

// Measure the steady-state gain of a 1200 Hz filter with a sine wave.
static double test_resonant_gain(int rate, double q, double frequency)
{
    Gen *gen = gen_create(resonant_(1200, q, sine_(frequency)));
    Eval eval = {.compute_flag = true};
    eval.params[EvalParamPitchTick] = 1.0 / rate;
    double energy = 0;
    int frames = rate / 20;
    for (int i = 0; i < 2 * frames; i++)
    {
        double sample = gen_eval(gen, &eval);
        if (i >= frames)
        {
            energy += sample * sample;
        }
    }
    gen_free(gen);
    return sqrt(2 * energy / frames);
}

static void test_resonant_rate(int rate)
{
    // The peak gain is Q. A tone an octave either side is attenuated.
    assert_double_range(test_resonant_gain(rate, 4, 1200), 3.99, 4.01);
    assert_double_range(test_resonant_gain(rate, 8, 1200), 7.99, 8.01);
    assert_double_range(test_resonant_gain(rate, 4, 600), 0, 1);
    assert_double_range(test_resonant_gain(rate, 4, 2400), 0, 1);

    // Restart between coefficient updates. The first sample is the entire strike.
    Gen *ring = gen_create(resonant_(1200, 80, impulse_create()));
    Eval eval = {.compute_flag = true};
    eval.params[EvalParamPitchTick] = 1.0 / rate;
    gen_eval(ring, &eval);
    gen_reset(ring);
    eval.compute_flag = false;
    double samples[4096];
    for (size_t i = 0; i < ARRAY_SIZE(samples); i++)
    {
        samples[i] = gen_eval(ring, &eval);
    }
    double frequency, db;
    fourier_find_dominant(samples, ARRAY_SIZE(samples), rate, &frequency, &db);
    assert_double_range(frequency, 1199, 1201);
    gen_free(ring);
    func_free();
}

void test_resonant(void)
{
    test_sample_rates(test_resonant_rate);
}
