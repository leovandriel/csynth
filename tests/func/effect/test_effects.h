#include "../../../src/func/effect/effects.h"
#include "../../../src/func/gen/impulse.h"
#include "../../util/test.h"

void test_effects(void)
{
    // A delayed impulse followed by echoes every two samples.
    Eval eval = {.compute_flag = true};
    eval.params[EvalParamTempoTick] = .125;
    eval.params[EvalParamSustainTick] = .25;
    Gen *gen = gen_create(reverb_(.5, .5, delay_(.25, impulse_create())));
    double expected[] = {0, 0, 1, 0, .5, 0, .25, 0, .125};
    for (size_t i = 0; i < ARRAY_SIZE(expected); i++)
    {
        assert_double_equal(gen_eval(gen, &eval), expected[i]);
    }
    gen_free(gen);

    // The first audible sample is the one at the requested offset.
    gen = gen_create(skip_(.25, timer(EvalParamTempoTick)));
    assert_double_equal(gen_eval(gen, &eval), .25);
    assert_double_equal(gen_eval(gen, &eval), .375);
    gen_reset(gen);
    assert_double_equal(gen_eval(gen, &eval), .25);
    gen_free(gen);

    gen = gen_create(delay_(-.2, timer(EvalParamTempoTick)));
    assert_double_equal(gen_eval(gen, &eval), .25);
    gen_free(gen);

    gen = gen_create(skip_(0, impulse_create()));
    assert_double_equal(gen_eval(gen, &eval), 1);
    gen_free(gen);

    // Starting between coefficient updates must still advance the oscillator.
    eval.compute_flag = false;
    eval.params[EvalParamPitchTick] = .125;
    gen = gen_create(skip_(.25, sine_(1)));
    assert_double_equal(gen_eval(gen, &eval), 1);
    assert(!eval.compute_flag);
    gen_free(gen);
    func_free();
}
