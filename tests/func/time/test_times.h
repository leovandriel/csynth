#include "../../../src/func/time/times.h"
#include "../../util/test.h"

void test_times(void)
{
    Eval eval = {0};
    eval.params[EvalParamPitchTick] = .125;
    eval.params[EvalParamTempoTick] = .25;
    eval.params[EvalParamSustainTick] = .5;

    // Nested modifiers affect only their own clock and only inside the branch.
    Func *clocks = add(timer(EvalParamPitchTick), timer(EvalParamTempoTick), timer(EvalParamSustainTick));
    Gen *scaled = gen_create(pitch_(2, tempo_(.5, sustain_(4, clocks))));
    assert_double_equal(gen_eval(scaled, &eval), 0);
    assert_double_equal(gen_eval(scaled, &eval), .25 + .125 + .125);
    assert_double_equal(eval.params[EvalParamPitchTick], .125);
    assert_double_equal(eval.params[EvalParamTempoTick], .25);
    assert_double_equal(eval.params[EvalParamSustainTick], .5);
    gen_free(scaled);

    // The same counter can restart, keep counting, or take one step per loop.
    Func *counter = sum(_(1));
    Gen *restart = gen_create(loop_(.5, counter));
    Gen *keep = gen_create(loop_(.5, continuous(counter)));
    Gen *step = gen_create(loop_(.5, sample(counter)));
    for (int i = 0; i < 8; i++)
    {
        assert_double_equal(gen_eval(restart, &eval), i % 2);
        assert_double_equal(gen_eval(keep, &eval), i);
        assert_double_equal(gen_eval(step, &eval), i / 2);
    }
    gen_free(restart);
    gen_free(keep);
    gen_free(step);
    func_free();
}
