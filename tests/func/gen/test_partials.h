#include "../../../src/func/gen/gens.h"
#include "../../util/test.h"

static size_t shape_calls;

static void test_shape(size_t count, Partial *parts, size_t control_count, const double *values)
{
    assert_long_equal(count, 1);
    shape_calls++;
    double gain = 1;
    for (size_t i = 0; i < control_count; i++)
    {
        gain += (double)(i + 1) * values[i];
    }
    parts[0] = (Partial){.ratio = 1, .gain = gain};
}

static void test_partial_controls(void)
{
    Eval eval = {0};
    Func *x = param(EvalParamVelocity);
    Func *y = param(EvalParamTempoTick);
    Func *z = param(EvalParamDisplayTick);
    Gen *fixed = gen_create(partials_at(ZERO, 1, test_shape));
    Gen *single = gen_create(partials_at(ZERO, 1, test_shape, x));
    assert_double_equal(gen_eval(fixed, &eval), 1);
    eval.params[EvalParamVelocity] = .5;
    assert_double_equal(gen_eval(single, &eval), 1.5);
    gen_free(single);
    gen_free(fixed);

    // Each voice remembers its own spectrum, even between compute ticks.
    Func *voice = partials_at(ZERO, 1, test_shape, x, y, z);
    Gen *a = gen_create(voice);
    Gen *b = gen_create(voice);
    shape_calls = 0;
    assert_double_equal(gen_eval(a, &eval), 1.5);
    assert_double_equal(gen_eval(a, &eval), 1.5);
    assert_long_equal(shape_calls, 1);
    eval.params[EvalParamTempoTick] = .25;
    assert_double_equal(gen_eval(b, &eval), 2);
    assert_double_equal(gen_eval(a, &eval), 2);
    assert_long_equal(shape_calls, 3);
    eval.params[EvalParamVelocity] = 0;
    eval.params[EvalParamDisplayTick] = .75;
    assert_double_equal(gen_eval(a, &eval), 3.75);
    assert_double_equal(gen_eval(a, &eval), 3.75);
    assert_long_equal(shape_calls, 4);
    gen_reset(a);
    assert_double_equal(gen_eval(a, &eval), 3.75);
    assert_long_equal(shape_calls, 5);
    gen_free(a);
    gen_free(b);
}

void test_partials(void)
{
    // Keep a private copy. A partial at 2.5 times the pitch flips sign after a full turn.
    Partial pair[] = {{.ratio = 1, .gain = .5}, {.ratio = 2.5, .gain = -.1, .decay = 2}};
    Func *note = partials(ONE, ARRAY_ARGS(pair));
    pair[0].gain = 0;
    Gen *gen = gen_create(note);
    Eval eval = {0};
    eval.params[EvalParamPitchTick] = 1;
    eval.params[EvalParamSustainTick] = .5;
    assert_double_equal(gen_eval(gen, &eval), .4);
    assert(fabs(gen_eval(gen, &eval) - (.5 + .1 * exp(-1))) < 1e-8);
    gen_reset(gen);
    assert_double_equal(gen_eval(gen, &eval), .4);
    gen_free(gen);

    gen = gen_create(partials(ONE, 0, NULL));
    assert_double_equal(gen_eval(gen, &eval), 0);
    gen_free(gen);
    // Sweep phase and age independently. No compute ticks during the sweep.
    Partial bell[] = {{1, .5, .8}, {2.71, .3, 2.4}, {5.15, -.2, 5}};
    gen = gen_create(partials_create(param(EvalParamPitchTick), param(EvalParamSustainTick), ARRAY_ARGS(bell)));
    for (int i = 0; i < 4096; i++)
    {
        double phase = i * 1.7 - 3000;
        double age = (i % 1000) * .004;
        eval.params[EvalParamPitchTick] = phase;
        eval.params[EvalParamSustainTick] = age;
        double expected = 0;
        for (size_t j = 0; j < ARRAY_SIZE(bell); j++)
        {
            Partial p = bell[j];
            expected += p.gain * exp(-age * p.decay) * cos(p.ratio * phase);
        }
        assert(fabs(gen_eval(gen, &eval) - expected) < 2e-7);
    }
    gen_free(gen);
    test_partial_controls();
    func_free();
}
