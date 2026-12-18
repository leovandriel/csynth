#include "../../../src/func/filter/filters.h"
#include "../../../src/func/gen/impulse.h"
#include "../../../src/util/fourier.h"
#include "../../util/test.h"

static void test_resonate_note(int rate, Func *note, double hz, double seconds)
{
    // Start between coefficient updates, as a delayed strike might.
    Eval eval = {0};
    eval.params[EvalParamPitchTick] = 1.0 / rate;
    eval.params[EvalParamSustainTick] = 1.0 / rate;
    Gen *gen = gen_create(note);
    double samples[4096];
    for (size_t i = 0; i < ARRAY_SIZE(samples); i++)
    {
        samples[i] = gen_eval(gen, &eval);
    }
    gen_free(gen);

    // Compare energy in consecutive 25 ms windows, each a whole number of cycles.
    double first = 0, second = 0;
    int window = rate / 40;
    for (int i = 0; i < window; i++)
    {
        first += samples[i] * samples[i];
        second += samples[window + i] * samples[window + i];
    }
    double decay = -.05 / log(second / first);
    assert_double_range(decay, seconds * .99, seconds * 1.01);

    double frequency, db;
    fourier_find_dominant(samples, ARRAY_SIZE(samples), rate, &frequency, &db);
    assert_double_range(frequency, hz - 1, hz + 1);
}

static void test_resonate_rate(int rate)
{
    Func *note = resonate_(440, .08, impulse_create());
    test_resonate_note(rate, note, 440, .08);
    test_resonate_note(rate, pitch_(2, note), 880, .08);
    test_resonate_note(rate, sustain_(2, note), 440, .16);
    test_resonate_note(rate, resonate(_(6000), _(.04), impulse_create()), 6000, .04);
    func_free();
}

void test_resonate(void)
{
    test_sample_rates(test_resonate_rate);
}
