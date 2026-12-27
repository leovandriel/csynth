#include "../../../src/func/comp/comps.h"
#include "../../../src/io/sampler.h"
#include "../../util/test.h"

static void test_quiet_duration(int rate)
{
    // One millisecond of uninterrupted quiet before the next signal.
    Func *notes = seq_seq(_(.0005), _(1));
    Sampler *sampler = sampler_create(rate, ARGS_FUNC(notes));
    assert_not_null(sampler);
    Gen *gen = sampler->channels[0]->gen;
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

static void test_rests(void)
{
    Eval eval = {0};
    eval.params[EvalParamTempoTick] = .25;
    Func *phrase = seq_loop_(.25, _(1), _(2), _(3));
    Gen *restart = gen_create(seq_loop_(.25, phrase, _(0)));
    Gen *resume = gen_create(seq_loop_(.25, continuous(phrase), _(0)));
    Gen *mute = gen_create(mul(seq_loop_(.25, _(1), _(0)), phrase));

    // Only the muted phrase advances through the rests.
    double restarted[] = {1, 0, 1, 0, 1, 0};
    double resumed[] = {1, 0, 2, 0, 3, 0};
    double muted[] = {1, 0, 3, 0, 2, 0};
    for (size_t i = 0; i < ARRAY_SIZE(restarted); i++)
    {
        assert_double_equal(gen_eval(restart, &eval), restarted[i]);
        assert_double_equal(gen_eval(resume, &eval), resumed[i]);
        assert_double_equal(gen_eval(mute, &eval), muted[i]);
    }
    gen_free(restart);
    gen_free(resume);
    gen_free(mute);
    func_free();
}

void test_comps(void)
{
    test_rests();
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
