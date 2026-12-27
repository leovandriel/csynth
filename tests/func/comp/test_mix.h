#include "../../../src/func/comp/comps.h"
#include "../../../src/func/time/times.h"
#include "../../util/test.h"

void test_mix(void)
{
    Eval eval = {0};
    eval.params[EvalParamTempoTick] = .125;

    // The same ramp starts from zero each time. Earlier ramps keep going.
    Func *ramp = sum(_(1));
    Gen *fixed = gen_create(mix_fix_(.25, ramp, ramp, ramp));
    Gen *offsets = gen_create(mix_abs(_(.5), ramp, _(0), ramp, _(.25), ramp));
    double expected[] = {0, 1, 2, 4, 6, 9, 12, 15};
    for (int pass = 0; pass < 2; pass++)
    {
        for (size_t i = 0; i < ARRAY_SIZE(expected); i++)
        {
            assert_double_equal(gen_eval(fixed, &eval), expected[i]);
            assert_double_equal(gen_eval(offsets, &eval), expected[i]);
        }
        gen_reset(fixed);
        gen_reset(offsets);
    }
    gen_free(fixed);
    gen_free(offsets);

    Gen *fast = gen_create(tempo_(2, mix_fix_(.25, _(1), _(2), _(4))));
    assert_double_equal(gen_eval(fast, &eval), 1);
    assert_double_equal(gen_eval(fast, &eval), 3);
    assert_double_equal(gen_eval(fast, &eval), 7);
    gen_free(fast);

    // A negative offset picks up a note already in progress.
    Gen *early = gen_create(mix_abs(_(-.25), ramp));
    assert_double_equal(gen_eval(early, &eval), 2);
    gen_free(early);

    // A changing interval only affects notes that have yet to start.
    Gen *live = gen_create(mix_fix(param(EvalParamVelocity), _(1), _(2), _(4)));
    eval.params[EvalParamVelocity] = .125;
    assert_double_equal(gen_eval(live, &eval), 1);
    eval.params[EvalParamVelocity] = .5;
    assert_double_equal(gen_eval(live, &eval), 3);
    assert_double_equal(gen_eval(live, &eval), 3);
    eval.params[EvalParamVelocity] = 0;
    assert_double_equal(gen_eval(live, &eval), 7);
    gen_free(live);

    // Simultaneous starts, including when the tempo clock is stopped.
    eval.params[EvalParamTempoTick] = 0;
    Gen *chord = gen_create(mix_fix_(0, _(1), _(2), _(4)));
    assert_double_equal(gen_eval(chord, &eval), 7);
    gen_free(chord);
    func_free();
}
