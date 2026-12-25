#include "../../../src/func/comp/comps.h"
#include "../../../src/func/effect/effects.h"
#include "../../util/test.h"

static void test_quiet_duration(int rate)
{
    // One millisecond of uninterrupted quiet before the next signal.
    Func *notes = seq_seq(_(.0005), _(1));
    Sampler *sampler = sampler_create(rate, ARGS_FUNC(notes));
    assert_not_null(sampler);
    Gen *gen = sampler->channels[0];
    for (int i = 0; i < (rate + 999) / 1000; i++)
    {
        assert_double_equal(gen_eval(gen, &sampler->eval), .0005);
    }
    assert_double_equal(gen_eval(gen, &sampler->eval), 1);
    gen_reset(gen);
    assert_double_equal(gen_eval(gen, &sampler->eval), .0005);
    sampler_free(sampler);
    func_free();
}

void test_comps(void)
{
    test_sample_rates(test_quiet_duration);
    Eval eval = {0};
    eval.params[EvalParamTempoTick] = .125;
    Gen *seq = gen_create(seq_loop_(.25, _(1), _(2), _(3), _(4)));
    for (int i = 0; i < 12; i++)
    {
        assert_double_equal(gen_eval(seq, &eval), 1 + (i / 2) % 4);
    }
    gen_free(seq);

    // Doubling the tempo halves the number of samples per step.
    Gen *fast = gen_create(tempo_(2, seq_fix_(.25, _(1), _(2), _(3))));
    for (int i = 1; i <= 3; i++)
    {
        assert_double_equal(gen_eval(fast, &eval), i);
    }
    assert_double_equal(gen_eval(fast, &eval), 0);
    assert_double_equal(eval.params[EvalParamTempoTick], .125);
    gen_free(fast);
    func_free();
}
