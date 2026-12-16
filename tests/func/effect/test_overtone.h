#include "../../../src/func/effect/overtone.h"
#include "../../../src/func/gen/param.h"
#include "../../util/test.h"

// With a pitch tick of 1, each voice contributes its pitch ratio times its gain.
static double octave_sum(int range, double gain)
{
    Gen *gen = gen_create(overtone_create(range, _(gain), param(EvalParamPitchTick)));
    Eval eval = {.compute_flag = true};
    eval.params[EvalParamPitchTick] = 1;
    double output = gen_eval(gen, &eval);
    assert_double_equal(eval.params[EvalParamPitchTick], 1);
    gen_free(gen);
    return output;
}

void test_overtone(void)
{
    assert_double_equal(octave_sum(1, -2), 1);
    assert_double_equal(octave_sum(-1, -2), 1);
    assert_double_equal(octave_sum(3, 0), 1 + 2 + 4);
    assert_double_equal(octave_sum(-3, 0), 1 + .5 + .25);
    // Halve the level at each octave.
    assert_double_equal(octave_sum(3, log(.25)), 1 + .5 * 2 + .25 * 4);
    func_free();
}
