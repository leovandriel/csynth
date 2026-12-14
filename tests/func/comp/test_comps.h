#include "../../../src/func/comp/comps.h"
#include "../../../src/func/effect/effects.h"
#include "../../util/test.h"

void test_comps(void)
{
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
